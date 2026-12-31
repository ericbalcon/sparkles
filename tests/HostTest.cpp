// Charge le VST3 comme un DAW : son sans interface, même rendu que le moteur seul, chaque réglage audible, état du projet.
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include "DiamondEngine.h"
using Buf = juce::AudioBuffer<float>;
static int fails = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "ok    " : "FAIL  ") << what << std::endl; if (! ok) ++fails; }

static Buf input (int n)
{
    Buf b (2, n);
    const double f[] = { 220, 277.18, 329.63, 440 };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / 48000.0, u = std::fmod (t, 1.0);
        double s = 0; for (double x : f) s += std::sin (juce::MathConstants<double>::twoPi * x * t);
        b.setSample (0, i, (float) (s * .08 * std::exp (-4 * u))); b.setSample (1, i, b.getSample (0, i) * .8f);
    }
    return b;
}
static Buf render (juce::AudioPluginInstance& p, const Buf& in, int block)
{
    p.releaseResources(); p.setPlayConfigDetails (2, 2, 48000, block); p.prepareToPlay (48000, block); p.reset();
    Buf out (in); juce::MidiBuffer m;
    for (int i = 0; i < in.getNumSamples(); i += block)
    { const int n = juce::jmin (block, in.getNumSamples() - i); Buf v (out.getArrayOfWritePointers(), 2, i, n); p.processBlock (v, m); }
    return out;
}
static double diff (const Buf& a, const Buf& b)
{ double d = 0, r = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) { const double x = a.getSample (c, i), y = b.getSample (c, i); d += (x - y) * (x - y); r += x * x; } return 10 * std::log10 ((d + 1e-20) / (r + 1e-20)); }
static bool finite (const Buf& b) { for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 4) return false; return true; }

// HostTest plugin.vst3 --editor capture.png : ouvre la façade pour de vrai, joue du son, photographie l'écran
static int showEditor (juce::AudioPluginInstance& p, const juce::String& png)
{
    struct Player : juce::Thread
    {
        Player (juce::AudioPluginInstance& i) : Thread ("audio"), p (i) {}
        void run() override
        {
            const auto in = input (48000 * 2); juce::MidiBuffer m; Buf b (2, 480);
            for (int k = 0; ! threadShouldExit(); k = (k + 480) % 96000) { for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, k, 480); p.processBlock (b, m); wait (10); }
        }
        juce::AudioPluginInstance& p;
    } player (p);
    p.setPlayConfigDetails (2, 2, 48000, 480); p.prepareToPlay (48000, 480); player.startThread();
    juce::Process::makeForegroundProcess();
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorIfNeeded());
        juce::DocumentWindow w ("diamondRain", juce::Colours::black, 0); w.setUsingNativeTitleBar (true);
        w.setContentNonOwned (ed.get(), true); w.setTopLeftPosition (20, 40); w.setVisible (true); w.toFront (true);
        std::cout << "fenetre " << ed->getWidth() << " x " << ed->getHeight() << std::endl;
        juce::MessageManager::getInstance()->runDispatchLoopUntil (9000);
       #if JUCE_MAC
        std::system (("screencapture -x " + png).toRawUTF8());
       #elif JUCE_LINUX
        std::system (("import -window root " + png).toRawUTF8());
       #endif
        w.setVisible (false); w.clearContentComponent();
    }
    player.stopThread (2000);
    const auto log = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("TripperMusic/diamondRain/ui-errors.txt");
    check (! log.existsAsFile(), "aucune erreur de la page"); if (log.existsAsFile()) std::cout << log.loadFileAsString() << std::endl;
    return fails ? 1 : 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) return 2;
    juce::VST3PluginFormat fmt; juce::OwnedArray<juce::PluginDescription> types;
    fmt.findAllTypesForFile (types, juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]).getFullPathName());
    check (types.size() == 1, "plugin trouve"); if (types.isEmpty()) return 1;
    auto make = [&] { juce::String e; auto p = fmt.createInstanceFromDescription (*types[0], 48000, 512, e); if (e.isNotEmpty()) std::cout << e << std::endl; return p; };
    auto p = make(); check (p != nullptr, "instance"); if (p == nullptr) return 1;
    if (argc > 3 && juce::String (argv[2]) == "--editor") return showEditor (*p, argv[3]);
    std::cout << types[0]->manufacturerName << " / " << types[0]->name << " / " << types[0]->version << " / " << types[0]->category << std::endl;

    const auto in = input (48000 * 3);
    const auto base = render (*p, in, 512);
    check (finite (base) && base.getRMSLevel (0, 96000, 48000) > 1e-3f, "son sans ouvrir l'interface");
    {
        auto e = std::make_unique<dr::Engine>(); dr::Params q; e->setParams (q); e->prepare (48000); e->reset();
        Buf out (2, in.getNumSamples());
        for (int i = 0; i < in.getNumSamples(); i += 512) { const int n = juce::jmin (512, in.getNumSamples() - i); e->process (in.getReadPointer (0, i), in.getReadPointer (1, i), out.getWritePointer (0, i), out.getWritePointer (1, i), n); }
        const double d = diff (out, base); check (d < -80, "meme rendu que le moteur seul : " + juce::String (d, 1) + " dB");
    }
    check (diff (base, render (*p, in, 512)) < -80, "rendu repetable");
    check (finite (render (*p, in, 37)), "blocs de 37 echantillons");

    for (auto* q : p->getParameters())
    {
        const auto name = q->getName (64); if (name.startsWith ("MIDI CC")) continue;
        const float old = q->getValue();
        double best = -200; for (float v : { 0.f, 1.f }) { q->setValue (v); const auto o = render (*p, in, 512); if (! finite (o)) check (false, name + " non fini"); best = juce::jmax (best, diff (base, o)); }
        q->setValue (old); check (best > -40, name + " audible : " + juce::String (best, 1) + " dB");
    }
    // état du projet
    juce::Random rnd (5); auto params = p->getParameters();
    for (auto* q : params) if (q->getName (64) != "Bypass")
    {
        float v = .1f + .8f * rnd.nextFloat(); const int steps = q->getNumSteps();
        if (steps > 1 && steps < 20) v = (float) juce::roundToInt (v * (float) (steps - 1)) / (float) (steps - 1);
        q->setValue (v);
    }
    const auto before = render (*p, in, 512);
    juce::MemoryBlock st; p->getStateInformation (st);
    auto p2 = make(); p2->setStateInformation (st.getData(), (int) st.getSize());
    bool same = true; for (int i = 0; i < params.size(); ++i) if (std::abs (params[i]->getValue() - p2->getParameters()[i]->getValue()) > 1e-3f) { same = false; std::cout << params[i]->getName (64) << std::endl; }
    check (same, "reglages retrouves"); const auto after = render (*p2, in, 512); const double d = diff (before, after);
    check (d < -20, "son retrouve : " + juce::String (d, 1) + " dB"); // arrondi des réglages par l'hôte : la pluie tombe à un cheveu près
    p2->getStateInformation (st); auto p3 = make(); p3->setStateInformation (st.getData(), (int) st.getSize());
    const double d3 = diff (after, render (*p3, in, 512)); check (d3 < -80, "projet rouvert puis rouvert, identique : " + juce::String (d3, 1) + " dB");
    float worst = 0; for (int i = 0; i < params.size(); ++i) worst = juce::jmax (worst, std::abs (params[i]->getValue() - p2->getParameters()[i]->getValue())); check (worst < 1e-5f, "ecart maximal d'un reglage : " + juce::String (worst, 9));
    const char junk[] = "pas un etat"; p2->setStateInformation (junk, sizeof junk); check (finite (render (*p2, in, 512)), "etat illisible ignore");
    std::cout << (fails ? "ECHEC" : "TOUT EST BON") << std::endl; return fails ? 1 : 0;
}
