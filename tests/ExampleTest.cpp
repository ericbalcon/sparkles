// Les exemples sonores du plugin : chacun se décode, boucle sans clic, s'arrête, et ne s'entend jamais dans un export.
#include <iostream>
#include "PluginProcessor.h"
#include "BinaryData.h"
static int fails = 0;
static void check (bool ok, const juce::String& t) { std::cout << (ok ? "ok    " : "FAIL  ") << t << std::endl; if (! ok) ++fails; }
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int size = 0; const char* txt = BinaryData::getNamedResource ("list_json", size);
    const auto list = juce::JSON::parse (juce::String::fromUTF8 (txt, size));
    check (list.getDynamicObject() != nullptr && list.getDynamicObject()->getProperties().size() >= 20, "liste des exemples");
    for (double sr : { 48000.0, 96000.0 })
    for (auto& e : list.getDynamicObject()->getProperties())
    {
        if (sr > 50000 && e.name.toString() != "harp1") continue;
        DiamondRainProcessor p; p.apvts.getParameter ("bypass")->setValueNotifyingHost (1.f); // le son sec seul
        p.setPlayConfigDetails (2, 2, sr, 480); p.prepareToPlay (sr, 480);
        const double secs = (double) e.value["len"] / 44100; const int loop = juce::roundToInt (secs * sr), n = loop * 2 + 4800;
        juce::AudioBuffer<float> out (2, n); out.clear(); juce::MidiBuffer m;
        check (p.playExample (e.name.toString()), e.name.toString());
        for (int i = 0; i + 480 <= n; i += 480) { juce::AudioBuffer<float> b (out.getArrayOfWritePointers(), 2, i, 480); p.processBlock (b, m); }
        // au raccord, le saut ne dépasse pas ceux de la boucle ; le deuxième tour est le même que le premier
        float jump = 0, most = 0; double d = 0, r = 0;
        const float* x = out.getReadPointer (0);
        for (int i = 2000; i < loop - 100; ++i) { most = juce::jmax (most, std::abs (x[i] - x[i - 1])); }
        for (int i = loop - 60; i < loop + 60; ++i) jump = juce::jmax (jump, std::abs (x[i] - x[i - 1]));
        for (int i = 4000; i < loop - 4800; ++i) { const double a = x[i], b = x[i + loop]; d += (a - b) * (a - b); r += a * a; }
        const float rms = out.getRMSLevel (0, 4800, loop - 4800);
        check (rms > .03f && rms < .3f && out.getMagnitude (0, n) < .95f, "   niveau " + juce::String (juce::Decibels::gainToDecibels (rms), 1) + " dB, crete " + juce::String (out.getMagnitude (0, n), 2));
        check (jump <= most && 10 * std::log10 (d / r) < -14, "   raccord " + juce::String (jump, 4) + " / " + juce::String (most, 4) + ", second tour " + juce::String (10 * std::log10 (d / r), 0) + " dB");
        juce::AudioBuffer<float> b (2, 4800); p.playExample ({}); b.clear(); p.processBlock (b, m); b.clear(); p.processBlock (b, m);
        check (b.getMagnitude (0, 4800) < 1e-4f, "   arret");
        p.playExample (e.name.toString()); p.setNonRealtime (true); b.clear(); p.processBlock (b, m); b.clear(); p.processBlock (b, m);
        check (b.getMagnitude (0, 4800) < 1e-4f, "   silence pendant un export");
    }
    { DiamondRainProcessor p; check (! p.playExample ("inconnu"), "exemple inconnu refuse"); }
    std::cout << (fails ? "ECHEC" : "TOUT EST BON") << std::endl; return fails ? 1 : 0;
}
