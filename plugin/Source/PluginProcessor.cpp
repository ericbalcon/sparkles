#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include <juce_audio_formats/juce_audio_formats.h>

DiamondRainProcessor::DiamondRainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "diamondRain", drp::createLayout()),
      engine (std::make_unique<dr::Engine>())
{
    for (int i = 0; i < dr::kNumParams; ++i)
        raw[i] = apvts.getRawParameterValue (drp::defs[i].id);
    bypassRaw = apvts.getRawParameterValue ("bypass");
}

bool DiamondRainProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void DiamondRainProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine->setParams (readParams());
    engine->prepare (sampleRate);
    seenEvents = engine->eventCount;
    bypassMix = bypassRaw->load() > .5f ? 1.f : 0.f;
    bypassStep = 1.f / (float) (.012 * sampleRate);
    msK = 1.f - std::exp (-1.f / (float) (.021 * sampleRate));
    msL = msR = 0;
    dry.setSize (2, juce::jmax (64, samplesPerBlock));
}

void DiamondRainProcessor::reset()
{
    engine->reset();
    seenEvents = engine->eventCount;
    msL = msR = 0;
}

dr::Params DiamondRainProcessor::readParams() const
{
    static_assert (sizeof (dr::Params) == sizeof (float) * (size_t) dr::kNumParams, "dr::Params = 23 floats");
    dr::Params p;
    auto* f = reinterpret_cast<float*> (&p);
    for (int i = 0; i < dr::kNumParams; ++i)
        f[i] = raw[i]->load (std::memory_order_relaxed);
    return p;
}

void DiamondRainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() < 2 || dry.getNumSamples() == 0) return;

    engine->setParams (readParams());
    const float target = bypassRaw->load() > .5f ? 1.f : 0.f;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const float* srcR = getTotalNumInputChannels() > 1 ? R : L;
    float* dL = dry.getWritePointer (0);
    float* dR = dry.getWritePointer (1);

    // l'hôte peut dépasser la taille annoncée : on traite par morceaux
    for (int done = 0; done < n;)
    {
        const int m = juce::jmin (n - done, dry.getNumSamples());
        for (int i = 0; i < m; ++i)
        {
            const float a = L[done + i], b = srcR[done + i];
            dL[i] = std::isfinite (a) ? a : 0.f; // un échantillon non fini resterait dans la queue
            dR[i] = std::isfinite (b) ? b : 0.f;
        }
        addExample (dL, dR, m);
        engine->process (dL, dR, L + done, R + done, m);
        for (int i = 0; i < m; ++i)
        {
            bypassMix = bypassMix < target ? juce::jmin (target, bypassMix + bypassStep) : juce::jmax (target, bypassMix - bypassStep);
            float& a = L[done + i];
            float& b = R[done + i];
            a += (dL[i] - a) * bypassMix;
            b += (dR[i] - b) * bypassMix;
            msL += (a * a - msL) * msK;
            msR += (b * b - msR) * msK;
        }
        done += m;
    }

    rmsL.store (std::sqrt (msL));
    rmsR.store (std::sqrt (msR));
    tail.store (engine->tailLevel);
    active.store (engine->activeDrops);

    const int count = engine->eventCount;
    int fresh = juce::jmin (count - seenEvents, 64);
    int s1, z1, s2, z2;
    fifo.prepareToWrite (fresh, s1, z1, s2, z2);
    int e = count - fresh;
    for (int i = 0; i < z1; ++i) fifoData[s1 + i] = engine->events[e++ & 63];
    for (int i = 0; i < z2; ++i) fifoData[s2 + i] = engine->events[e++ & 63];
    fifo.finishedWrite (z1 + z2);
    seenEvents = count;
}

int DiamondRainProcessor::readEvents (dr::DropEvent* dest, int max)
{
    int s1, z1, s2, z2;
    fifo.prepareToRead (juce::jmin (max, fifo.getNumReady()), s1, z1, s2, z2);
    for (int i = 0; i < z1; ++i) *dest++ = fifoData[s1 + i];
    for (int i = 0; i < z2; ++i) *dest++ = fifoData[s2 + i];
    fifo.finishedRead (z1 + z2);
    return z1 + z2;
}

bool DiamondRainProcessor::playExample (const juce::String& id)
{
    if (id.isEmpty()) { wantedExample = nullptr; return true; }
    auto& slot = examples[id];
    if (slot == nullptr)
    {
        int size = 0, listSize = 0;
        const char* data = BinaryData::getNamedResource ((id + "_mp3").toRawUTF8(), size);
        const char* list = BinaryData::getNamedResource ("list_json", listSize);
        const int length = list == nullptr ? 0 : (int) juce::JSON::parse (juce::String::fromUTF8 (list, listSize))[juce::Identifier (id)]["len"];
        juce::MP3AudioFormat mp3;
        std::unique_ptr<juce::AudioFormatReader> reader;
        if (data != nullptr) reader.reset (mp3.createReaderFor (new juce::MemoryInputStream (data, (size_t) size, false), true));
        if (reader == nullptr || length <= 0 || reader->lengthInSamples < length + examplePre + 8) { examples.erase (id); return false; }
        auto ex = std::make_unique<Example>();
        ex->audio.setSize (2, (int) reader->lengthInSamples);
        reader->read (&ex->audio, 0, ex->audio.getNumSamples(), 0, true, true);
        ex->length = length;
        slot = std::move (ex);
    }
    wantedExample = slot.get();
    return true;
}

void DiamondRainProcessor::addExample (float* L, float* R, int n)
{
    const auto* want = isNonRealtime() ? nullptr : wantedExample.load(); // jamais dans un export
    if (playing == nullptr && want == nullptr) return;
    const double inc = exampleRate / getSampleRate();
    const float fade = (float) (1.0 / (.012 * getSampleRate()));
    for (int i = 0; i < n; ++i)
    {
        if (playing != want)
        {
            playGain -= fade;
            if (playing == nullptr || playGain <= 0) { playing = want; playPos = 0; playGain = 0; }
        }
        else if (playGain < 1.f) playGain = juce::jmin (1.f, playGain + fade);
        if (playing == nullptr) return;
        const int k = examplePre + (int) playPos;
        const float f = (float) (playPos - std::floor (playPos));
        auto at = [&] (int c) // Hermite, comme les retards du moteur
        {
            const float* s = playing->audio.getReadPointer (c, k - 1);
            const float c1 = .5f * (s[2] - s[0]), c2 = s[0] - 2.5f * s[1] + 2.f * s[2] - .5f * s[3], c3 = .5f * (s[3] - s[0]) + 1.5f * (s[1] - s[2]);
            return ((c3 * f + c2) * f + c1) * f + s[1];
        };
        L[i] += at (0) * playGain;
        R[i] += at (1) * playGain;
        playPos += inc;
        if (playPos >= playing->length) playPos -= playing->length;
    }
}

juce::AudioProcessorEditor* DiamondRainProcessor::createEditor() { return new DiamondRainEditor (*this); }

void DiamondRainProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto tree = apvts.copyState();
    const auto s = getUi();
    tree.setProperty ("uiPreset", s.preset, nullptr);
    tree.setProperty ("uiDirty", s.dirty, nullptr);
    tree.setProperty ("uiZoom", s.zoom, nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, dest);
}

void DiamondRainProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    UiState s;
    s.preset = tree.getProperty ("uiPreset", s.preset).toString();
    s.dirty = (bool) tree.getProperty ("uiDirty", false);
    s.zoom = (int) tree.getProperty ("uiZoom", 0);
    apvts.replaceState (tree);
    setUi (s);
    ++restoreCount;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DiamondRainProcessor(); }
