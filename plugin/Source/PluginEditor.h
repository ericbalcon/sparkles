#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <set>
#include "PluginProcessor.h"

// L'interface est la page HTML embarquée (src/index.html + src/bridge.js). Elle ne produit aucun son.
// Les messages sont décrits en tête de src/bridge.js.
class DiamondRainEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DiamondRainEditor (DiamondRainProcessor&);
    ~DiamondRainEditor() override;
    void resized() override;

private:
    void timerCallback() override;
    void handle (const juce::String& id, const juce::var&);
    void sendRestore();
    void sendChanges();
    void applyZoom (int percent);
    void emit (const juce::String& id, std::initializer_list<std::pair<const char*, juce::var>> props);
    void note (const juce::String& text) { emit ("note", { { "text", text } }); }
    juce::WebBrowserComponent::Options makeOptions();
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);
    static juce::File dataDir();
    static juce::File presetFile (const juce::String& name);

    DiamondRainProcessor& proc;
    // Tout ce que touchent les événements de la WebView est déclaré AVANT browser (détruit après elle).
    float sent[dr::kNumParams + 1] {};
    std::set<juce::String> gestures;
    bool ready = false;
    int tick = 0, seenRestore = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::WebBrowserComponent browser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DiamondRainEditor)
};
