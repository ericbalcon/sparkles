#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <memory>
#include <map>
#include "Params.h"

class DiamondRainProcessor : public juce::AudioProcessor
{
public:
    DiamondRainProcessor();
    ~DiamondRainProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 40.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ce que l'interface doit retrouver avec le projet, en plus des paramètres (jamais lu par le thread audio)
    struct UiState { juce::String preset { "Cut glass" }; bool dirty = false; int zoom = 0; }; // zoom 0 = pas encore choisi
    UiState getUi() const { const juce::ScopedLock l (uiLock); return ui; }
    void setUi (const UiState& s) { const juce::ScopedLock l (uiLock); ui = s; }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> restoreCount { 0 };   // augmente quand l'hôte recharge un état

    // audio -> interface, sans verrou
    std::atomic<float> rmsL { 0 }, rmsR { 0 }, tail { 0 };
    std::atomic<int> active { 0 };
    int readEvents (dr::DropEvent* dest, int max);

    // exemples sonores : décodés sur le thread de l'interface, joués à l'entrée de l'effet. id vide = arrêt
    bool playExample (const juce::String& id);

private:
    dr::Params readParams() const;
    std::unique_ptr<dr::Engine> engine;
    std::atomic<float>* raw[dr::kNumParams] {};
    std::atomic<float>* bypassRaw = nullptr;
    float bypassMix = 0, bypassStep = .002f, msL = 0, msR = 0, msK = .001f;
    int seenEvents = 0;
    juce::AudioBuffer<float> dry;
    juce::AbstractFifo fifo { 256 };
    dr::DropEvent fifoData[256];
    struct Example { juce::AudioBuffer<float> audio; int length = 0; };
    static constexpr double exampleRate = 44100.0;
    static constexpr int examplePre = 6615;                  // 0,15 s de débord avant et après la boucle
    void addExample (float* L, float* R, int n);
    std::map<juce::String, std::unique_ptr<Example>> examples; // jamais vidé avant la fin : le thread audio peut les lire
    std::atomic<const Example*> wantedExample { nullptr };
    const Example* playing = nullptr;
    double playPos = 0;
    float playGain = 0;
    juce::CriticalSection uiLock;
    UiState ui;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DiamondRainProcessor)
};
