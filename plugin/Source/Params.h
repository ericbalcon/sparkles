#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DiamondEngine.h"

// Mêmes identifiants, mêmes courbes et même ordre que le tableau P de src/index.html (et que dr::Params).
namespace drp
{
enum Kind { Pct, Sec, Len, Times, Ms, PerSec, Oct, Grav, Db, Hz, List, Switch };
struct Def { const char* id; const char* name; bool isLog; float lo, hi, def; Kind kind; const char* items; };

inline const Def defs[dr::kNumParams] = {
    { "length",   "Length",        true,  .3f, 30.f, 5.f,   Len,    nullptr },
    { "tone",     "Tone",          false, 0, 1, .6f,        Pct,    nullptr },
    { "size",     "Size",          false, .5f, 2, 1,        Times,  nullptr },
    { "predelay", "Pre-delay",     false, 0, 250, 10,       Ms,     nullptr },
    { "shimmer",  "Shimmer",       false, 0, 1, .25f,       Pct,    nullptr },
    { "rate",     "Rate",          true,  .5f, 200, 14,     PerSec, nullptr },
    { "decay",    "Decay",         true,  .05f, 10, 1.2f,   Sec,    nullptr },
    { "density",  "Density",       false, 0, 1, .4f,        Pct,    nullptr },
    { "height",   "Height",        false, -2.f / 3.f, 1, .5f, Oct,  nullptr },
    { "gravity",  "Gravity",       false, -1, 1, 0,         Grav,   nullptr },
    { "facets",   "Color",         false, 0, 1, .25f,       Pct,    nullptr },
    { "rain",     "Rain",          false, 0, 1, .6f,        Pct,    nullptr },
    { "width",    "Width",         false, 0, 1, 1,          Pct,    nullptr },
    { "mix",      "Mix",           false, 0, 1, .25f,       Pct,    nullptr },
    { "freeze",   "Freeze",        false, 0, 1, 0,          Switch, nullptr },
    { "level",    "Wet level",     false, -24, 6, 0,        Db,     nullptr },
    { "lowcut",   "Low cut",       true,  20, 1000, 70,     Hz,     nullptr },
    { "drift",    "Drift",         false, 0, 1, .15f,       Pct,    nullptr },
    { "duck",     "Duck",          false, 0, 1, 0,          Pct,    nullptr },
    { "space",    "Space",         false, 0, 5, 0,          List,   "Hall|Plate|Room|Spring|Bloom|Tape" },
    { "glint",    "Glint",         false, 0, 7, 0,          List,   "Glass|Bell|String|Air|Fragment|Water|Dust|Choir" },
    { "pattern",  "Pattern",       false, 0, 4, 0,          List,   "Scatter|Pulse|Clusters|Climb|Fall" },
    { "shift",    "Shimmer pitch", false, 0, 4, 3,          List,   "-12|+5|+7|+12|+19" },
};

inline juce::String text (Kind k, float v)
{
    switch (k)
    {
        case Pct:    return juce::String (juce::roundToInt (v * 100.f)) + " %";
        case Len:    if (v >= dr::kInfLength) return "Infinite"; [[fallthrough]];
        case Sec:    return v < 1.f ? juce::String (juce::roundToInt (v * 1000.f)) + " ms" : juce::String (v, 1) + " s";
        case Times:  return "x " + juce::String (v, 2);
        case Ms:     return juce::String (juce::roundToInt (v)) + " ms";
        case PerSec: return (v < 10.f ? juce::String (v, 1) : juce::String (juce::roundToInt (v))) + " /s";
        case Oct:    return (v > 0 ? "+" : "") + juce::String (v * 3.f, 1) + " oct";
        case Grav:   { const int n = juce::roundToInt (v * 100.f); return n == 0 ? juce::String ("Still") : (n > 0 ? "Fall " : "Rise ") + juce::String (std::abs (n)); }
        case Db:     return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB";
        case Hz:     return juce::String (juce::roundToInt (v)) + " Hz";
        case List: case Switch: break;
    }
    return juce::String (v);
}

inline float value (const Def& d, const juce::String& t)
{
    const float n = t.retainCharacters ("0123456789.-").getFloatValue();
    switch (d.kind)
    {
        case Len: if (t.trim().startsWithIgnoreCase ("inf")) return d.hi; [[fallthrough]];
        case Sec: return t.containsIgnoreCase ("ms") ? n * .001f : n;
        case Pct: return n * .01f;
        case Oct: return n / 3.f;
        case Grav: return t.containsIgnoreCase ("rise") ? -n * .01f : n * .01f;
        case Times: case Ms: case PerSec: case Db: case Hz: case List: case Switch: break;
    }
    return n;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& d : defs)
    {
        const juce::ParameterID pid { d.id, 1 };
        if (d.kind == List)
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, juce::StringArray::fromTokens (d.items, "|", ""), (int) d.def));
        else if (d.kind == Switch)
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > .5f));
        else
        {
            auto range = d.isLog
                ? juce::NormalisableRange<float> (d.lo, d.hi,
                      [] (float a, float b, float t) { return t >= 1.f ? b : a * std::pow (b / a, t); },
                      [] (float a, float b, float v) { return juce::jlimit (0.f, 1.f, std::log (juce::jmax (a, v) / a) / std::log (b / a)); },
                      [] (float a, float b, float v) { return juce::jlimit (a, b, v); })
                : juce::NormalisableRange<float> (d.lo, d.hi);
            const Def* dp = &d;
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, range, d.def,
                juce::AudioParameterFloatAttributes()
                    .withStringFromValueFunction ([dp] (float v, int) { return text (dp->kind, v); })
                    .withValueFromStringFunction ([dp] (const juce::String& s) { return value (*dp, s); })));
        }
    }
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return layout;
}
}
