#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include "Params.h"

namespace mck
{
inline const std::array<const char*, kNumColours> colourNames { "red", "orange", "yellow", "green", "blue", "purple" };

inline juce::Colour rainbowColour (int i)
{
    static const juce::uint32 c[] = { 0xffff3b3b, 0xffff9d2e, 0xffffe83a, 0xff3bff6a, 0xff3b9dff, 0xffb45cff };
    return juce::Colour (c[juce::jlimit (0, 5, i)]);
}

inline juce::String titleCase (const juce::String& s)
{
    return s.substring (0, 1).toUpperCase() + s.substring (1);
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addF = [&] (const String& id, const String& name, float lo, float hi, float def,
                     const String& unit, int decimals, float skewCentre = 0.0f)
    {
        NormalisableRange<float> r (lo, hi);
        if (skewCentre > 0.0f) r.setSkewForCentre (skewCentre);
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID (id, 1), name, r, def,
            AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals, unit] (float v, int)
                {
                    return String (v, decimals) + (unit.isEmpty() ? String() : " " + unit);
                })));
    };
    auto addB = [&] (const String& id, const String& name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID (id, 1), name, def));
    };
    auto addC = [&] (const String& id, const String& name, const StringArray& items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID (id, 1), name, items, def));
    };
    auto addI = [&] (const String& id, const String& name, int lo, int hi, int def)
    {
        layout.add (std::make_unique<AudioParameterInt> (ParameterID (id, 1), name, lo, hi, def));
    };

    // Global / amplitude
    addF ("master",     "Master Volume", 0.0f, 1.5f, 0.8f, "", 2);
    addF ("length",     "Kick Length",   50.0f, 1500.0f, 450.0f, "ms", 0, 400.0f);
    addF ("ampAttack",  "Attack",        0.0f, 50.0f, 0.5f, "ms", 1, 5.0f);
    addF ("ampDecay",   "Decay",         20.0f, 1500.0f, 400.0f, "ms", 0, 300.0f);
    addF ("ampRelease", "Release",       2.0f, 500.0f, 40.0f, "ms", 0, 60.0f);
    addB ("oneShot",    "One-Shot",      true);
    addB ("choke",      "Choke",         true);
    addF ("velSens",    "Velocity",      0.0f, 1.0f, 0.5f, "", 2);
    addB ("keyTrack",   "Key Track",     false);
    addI ("rootNote",   "Root Note",     0, 127, 60);

    // Oscillator
    addC ("oscWave", "Waveform", StringArray { "Sine", "Triangle", "Saw", "Square", "Custom" }, 0);
    for (int k = 0; k < kNumHarmonics; ++k)
        addF ("harm" + String (k + 1), "Harmonic " + String (k + 1), 0.0f, 1.0f, k == 0 ? 1.0f : 0.0f, "", 2);
    addF ("oscLevel",   "Osc Level",   0.0f, 1.0f, 0.9f, "", 2);
    addF ("freq",       "Frequency",   20.0f, 300.0f, 50.0f, "Hz", 1, 70.0f);
    addF ("pitchStart", "Pitch Start", 50.0f, 3000.0f, 500.0f, "Hz", 0, 500.0f);
    addF ("pitchDecay", "Pitch Decay", 2.0f, 500.0f, 60.0f, "ms", 0, 60.0f);
    addF ("pitchCurve", "Pitch Curve", 0.0f, 1.0f, 0.4f, "", 2);

    // FM / PM
    addF ("fmAmount", "FM Amount", 0.0f, 1.0f, 0.0f, "", 2);
    addF ("fmRatio",  "FM Ratio",  0.25f, 8.0f, 1.0f, "x", 2, 1.5f);
    addF ("fmDecay",  "FM Decay",  2.0f, 500.0f, 60.0f, "ms", 0, 60.0f);
    addF ("pmAmount", "Phase Mod", 0.0f, 1.0f, 0.0f, "", 2);

    // Sub
    addF ("subLevel", "Sub Level", 0.0f, 1.0f, 0.4f, "", 2);
    addC ("subMult",  "Sub Freq",  StringArray { "1x", "0.5x" }, 0);
    addF ("subDecay", "Sub Decay", 50.0f, 1500.0f, 350.0f, "ms", 0, 300.0f);

    // Punch
    addF ("punchLevel", "Punch Level", 0.0f, 1.0f, 0.35f, "", 2);
    addF ("punchTone",  "Punch Tone",  200.0f, 9000.0f, 2500.0f, "Hz", 0, 1500.0f);
    addF ("punchDecay", "Punch Decay", 1.0f, 80.0f, 10.0f, "ms", 1, 15.0f);
    addF ("punchNoise", "Punch Noise", 0.0f, 1.0f, 0.5f, "", 2);

    // Rainbow
    addF ("rbLevel",      "Rainbow Level",       0.0f, 1.0f, 0.7f, "", 2);
    addF ("rbDecay",      "Rainbow Decay",       20.0f, 1500.0f, 280.0f, "ms", 0, 250.0f);
    addF ("rbPitchDecay", "Rainbow Pitch Decay", 2.0f, 500.0f, 110.0f, "ms", 0, 70.0f);

    const float defFreq[6]  = { 50.0f, 95.0f, 145.0f, 215.0f, 320.0f, 480.0f };
    const float defVol[6]   = { 0.55f, 0.40f, 0.30f, 0.22f, 0.12f, 0.08f };
    const float defSweep[6] = { 1.0f, 1.4f, 1.8f, 2.0f, 2.2f, 2.4f };
    for (int i = 0; i < kNumColours; ++i)
    {
        const String id (colourNames[(size_t) i]);
        const String nm = titleCase (id);
        addF (id + "Freq",  nm + " Freq",  20.0f, 4000.0f, defFreq[i], "Hz", 0, 300.0f);
        addF (id + "Vol",   nm + " Volume", 0.0f, 1.0f, defVol[i], "", 2);
        addF (id + "Pitch", nm + " Pitch", 0.0f, 4.0f, defSweep[i], "oct", 2);
        addF (id + "Dist",  nm + " Distortion", 0.0f, 1.0f, 0.0f, "", 2);
    }

    // Master effects
    addF ("distDrive",   "Distortion",   0.0f, 1.0f, 0.2f, "", 2);
    addF ("distMix",     "Dist Mix",     0.0f, 1.0f, 1.0f, "", 2);
    addF ("satAmount",   "Saturation",   0.0f, 1.0f, 0.3f, "", 2);
    addF ("clipDrive",   "Clip Drive",   0.0f, 24.0f, 0.0f, "dB", 1);
    addF ("clipCeiling", "Clip Ceiling", 0.1f, 1.0f, 1.0f, "", 2);

    return layout;
}

inline Params readParams (juce::AudioProcessorValueTreeState& s)
{
    auto f = [&s] (const juce::String& id) { return s.getRawParameterValue (id)->load(); };
    Params p;
    p.master = f ("master");   p.length = f ("length");   p.atk = f ("ampAttack");
    p.dec = f ("ampDecay");    p.rel = f ("ampRelease");
    p.oneShot = f ("oneShot") > 0.5f;   p.choke = f ("choke") > 0.5f;
    p.velSens = f ("velSens");          p.keyTrack = f ("keyTrack") > 0.5f;
    p.root = (int) std::lround (f ("rootNote"));
    p.wave = (int) std::lround (f ("oscWave"));
    for (int k = 0; k < kNumHarmonics; ++k) p.harm[k] = f ("harm" + juce::String (k + 1));
    p.oscLevel = f ("oscLevel"); p.freq = f ("freq"); p.pStart = f ("pitchStart");
    p.pDecay = f ("pitchDecay"); p.pCurve = f ("pitchCurve");
    p.fmAmt = f ("fmAmount"); p.fmRatio = f ("fmRatio"); p.fmDecay = f ("fmDecay"); p.pmAmt = f ("pmAmount");
    p.subLevel = f ("subLevel"); p.subMult = (int) std::lround (f ("subMult")); p.subDecay = f ("subDecay");
    p.punchLevel = f ("punchLevel"); p.punchTone = f ("punchTone");
    p.punchDecay = f ("punchDecay"); p.punchNoise = f ("punchNoise");
    p.rbLevel = f ("rbLevel"); p.rbDecay = f ("rbDecay"); p.rbPDecay = f ("rbPitchDecay");
    for (int i = 0; i < kNumColours; ++i)
    {
        const juce::String id (colourNames[(size_t) i]);
        p.col[i].freq = f (id + "Freq");  p.col[i].vol = f (id + "Vol");
        p.col[i].sweep = f (id + "Pitch"); p.col[i].dist = f (id + "Dist");
    }
    p.distDrive = f ("distDrive"); p.distMix = f ("distMix"); p.satAmt = f ("satAmount");
    p.clipDrive = f ("clipDrive"); p.clipCeil = f ("clipCeiling");
    return p;
}
}
