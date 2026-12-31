#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
constexpr int kBaseW = 1180, kBaseH = 700;
const char* paramId (int i) { return i < dr::kNumParams ? drp::defs[i].id : "bypass"; }
}

juce::File DiamondRainEditor::dataDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("TripperMusic").getChildFile ("diamondRain");
}

juce::File DiamondRainEditor::presetFile (const juce::String& name)
{
    // createLegalFileName peut confondre deux noms (« a/b » et « ab ») : on ajoute alors une empreinte
    auto legal = juce::File::createLegalFileName (name).trim();
    if (legal != name || legal.startsWithChar ('.')) legal = legal.trimCharactersAtStart (".") + " " + juce::String::toHexString (name.hashCode());
    return dataDir().getChildFile ("Presets").getChildFile (legal + ".json");
}

juce::WebBrowserComponent::Options DiamondRainEditor::makeOptions()
{
    auto o = juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}
                                     .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("diamondRain_WebView2")))
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const juce::String& url) { return getResource (url); });
    for (auto* id : { "hello", "param", "gesture", "preset", "presetSave", "presetDelete", "exportPresets", "importPresets", "zoom", "example", "uiError" })
        o = o.withEventListener (id, [this, name = juce::String (id)] (const juce::var& v) { handle (name, v); });
    return o;
}

DiamondRainEditor::DiamondRainEditor (DiamondRainProcessor& p)
    : AudioProcessorEditor (p), proc (p), browser (makeOptions())
{
    addAndMakeVisible (browser);
    int z = proc.getUi().zoom;
    if (z == 0)
    {
        // première ouverture : la plus grande taille qui tient à l'écran
        z = 70;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            for (int c : { 85, 100 })
                if (kBaseW * c / 100 <= d->userArea.getWidth() - 20 && kBaseH * c / 100 <= d->userArea.getHeight() - 90) z = c;
    }
    applyZoom (z);
    browser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    startTimerHz (30);
}

DiamondRainEditor::~DiamondRainEditor()
{
    stopTimer();
    proc.playExample ({}); // sans la façade, plus de bouton Stop
    ready = false;
    for (auto& id : gestures)
        if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
    gestures.clear();
}

void DiamondRainEditor::resized() { browser.setBounds (getLocalBounds()); }

void DiamondRainEditor::applyZoom (int percent)
{
    percent = percent <= 70 ? 70 : percent <= 85 ? 85 : percent <= 100 ? 100 : 125;
    auto s = proc.getUi();
    s.zoom = percent;
    proc.setUi (s);
    setSize (kBaseW * percent / 100, kBaseH * percent / 100);
}

std::optional<juce::WebBrowserComponent::Resource> DiamondRainEditor::getResource (const juce::String& url)
{
    const auto path = url.fromFirstOccurrenceOf (juce::WebBrowserComponent::getResourceProviderRoot(), false, false);
    if (path.isEmpty() || path == "/" || path.endsWith ("index.html"))
    {
        const auto* d = reinterpret_cast<const std::byte*> (BinaryData::ui_html);
        return juce::WebBrowserComponent::Resource { std::vector<std::byte> (d, d + BinaryData::ui_htmlSize), "text/html" };
    }
    return std::nullopt;
}

void DiamondRainEditor::emit (const juce::String& id, std::initializer_list<std::pair<const char*, juce::var>> props)
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    for (auto& [k, v] : props) o->setProperty (k, v);
    browser.emitEventIfBrowserIsVisible (id, juce::var (o.get()));
}

void DiamondRainEditor::handle (const juce::String& id, const juce::var& v)
{
    if (id == "hello") { sendRestore(); ready = true; }
    else if (id == "param")
    {
        const auto pid = v["id"].toString();
        for (int i = 0; i <= dr::kNumParams; ++i)
            if (pid == paramId (i))
            {
                auto* prm = proc.apvts.getParameter (pid);
                const double t = v["t"];
                if (! std::isfinite (t)) return;
                prm->setValueNotifyingHost (juce::jlimit (0.f, 1.f, (float) t));
                sent[i] = prm->getValue(); // ne pas renvoyer sa propre valeur à l'interface
            }
    }
    else if (id == "gesture")
    {
        const auto pid = v["id"].toString();
        if (auto* prm = proc.apvts.getParameter (pid))
        {
            if ((bool) v["on"]) { if (gestures.insert (pid).second) prm->beginChangeGesture(); }
            else if (gestures.erase (pid) > 0) prm->endChangeGesture();
        }
    }
    else if (id == "preset")
    {
        auto s = proc.getUi();
        const auto name = v["name"].toString();
        const bool dirty = v["dirty"];
        if (name.isEmpty() || (name == s.preset && dirty == s.dirty)) return;
        s.preset = name; s.dirty = dirty;
        proc.setUi (s);
        proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails {}.withNonParameterStateChanged (true));
    }
    else if (id == "presetSave")
    {
        const auto name = v["name"].toString();
        const auto values = juce::JSON::parse (v["values"].toString());
        if (name.isEmpty() || ! values.isObject()) return;
        juce::DynamicObject::Ptr one = new juce::DynamicObject(), all = new juce::DynamicObject();
        all->setProperty (name, values);
        one->setProperty ("format", "diamondRain");
        one->setProperty ("version", 1);
        one->setProperty ("presets", juce::var (all.get())); // même format que l'export : chaque fichier s'importe aussi
        const auto f = presetFile (name);
        if (f.getParentDirectory().createDirectory().failed() || ! f.replaceWithText (juce::JSON::toString (juce::var (one.get()))))
            note ("The preset could not be saved in Documents/TripperMusic/diamondRain.");
    }
    else if (id == "presetDelete") presetFile (v["name"].toString()).deleteFile();
    else if (id == "exportPresets")
    {
        chooser = std::make_unique<juce::FileChooser> ("Export presets", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("diamondRain presets.json"), "*.json");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
            [this, text = v["data"].toString()] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f != juce::File()) note (f.withFileExtension ("json").replaceWithText (text) ? "Presets exported." : "The file could not be written.");
            });
    }
    else if (id == "importPresets")
    {
        chooser = std::make_unique<juce::FileChooser> ("Import presets", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.json");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f.existsAsFile() && f.getSize() < 8 * 1024 * 1024) emit ("importData", { { "data", f.loadFileAsString() } });
            });
    }
    else if (id == "example") { if (! proc.playExample (v["id"].toString())) note ("This sound example could not be read."); }
    else if (id == "zoom") applyZoom ((int) v["z"]);
    else if (id == "uiError")
    {
        const auto f = dataDir().getChildFile ("ui-errors.txt");
        dataDir().createDirectory();
        if (f.getSize() < 256 * 1024) f.appendText (juce::Time::getCurrentTime().toString (true, true) + "  " + v["m"].toString() + "\n");
    }
}

void DiamondRainEditor::sendRestore()
{
    juce::DynamicObject::Ptr values = new juce::DynamicObject();
    for (int i = 0; i <= dr::kNumParams; ++i)
        values->setProperty (paramId (i), sent[i] = proc.apvts.getParameter (paramId (i))->getValue());
    juce::Array<juce::var> files;
    for (auto& f : dataDir().getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.json"))
        if (f.getSize() < 1024 * 1024) files.add (f.loadFileAsString());
    seenRestore = proc.restoreCount.load();
    dr::DropEvent old[256];
    proc.readEvents (old, 256);
    const auto s = proc.getUi();
    emit ("restore", { { "values", juce::var (values.get()) }, { "preset", s.preset }, { "dirty", s.dirty }, { "zoom", s.zoom }, { "presets", files } });
}

void DiamondRainEditor::sendChanges()
{
    juce::DynamicObject::Ptr values = new juce::DynamicObject();
    for (int i = 0; i <= dr::kNumParams; ++i)
    {
        const float t = proc.apvts.getParameter (paramId (i))->getValue();
        if (std::abs (t - sent[i]) > 1e-5f) values->setProperty (paramId (i), sent[i] = t);
    }
    if (values->getProperties().size() > 0) emit ("state", { { "values", juce::var (values.get()) } });
}

void DiamondRainEditor::timerCallback()
{
    if (! ready) return;
    if (seenRestore != proc.restoreCount.load())
    {
        if (const int z = proc.getUi().zoom; z > 0) applyZoom (z);
        else applyZoom (juce::roundToInt (getWidth() * 100.0 / kBaseW));
        sendRestore();
        return;
    }
    dr::DropEvent ev[64];
    const int n = proc.readEvents (ev, 64);
    juce::Array<juce::var> list;
    for (int i = 0; i < n; ++i) list.addArray (juce::Array<juce::var> { ev[i].freq, ev[i].amp, ev[i].pan, ev[i].decay });
    emit ("st", { { "l", proc.rmsL.load() }, { "r", proc.rmsR.load() }, { "tail", proc.tail.load() }, { "n", proc.active.load() }, { "ev", list } });
    if (++tick % 2 == 0) sendChanges();
}
