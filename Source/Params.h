#pragma once
// Plain-data snapshot of every parameter. No JUCE dependency, so the DSP can be tested on its own.
namespace mck
{
inline constexpr int kNumColours   = 6;
inline constexpr int kNumHarmonics = 8;

struct ColourLayer
{
    float freq = 50.0f;   // Hz   - resting frequency of the layer
    float vol = 0.0f;     // 0..1
    float sweep = 1.0f;   // octaves the layer starts above its resting frequency
    float dist = 0.0f;    // 0..1 per-colour distortion
};

struct Params
{
    float master = 0.8f;
    float length = 450.0f, atk = 0.5f, dec = 400.0f, rel = 40.0f;   // ms
    bool  oneShot = true, choke = true;
    float velSens = 0.5f;
    bool  keyTrack = false;
    int   root = 60;

    int   wave = 0;                                  // 0 sine,1 tri,2 saw,3 square,4 custom
    float harm[kNumHarmonics] = { 1, 0, 0, 0, 0, 0, 0, 0 };
    float oscLevel = 0.9f, freq = 50.0f, pStart = 500.0f, pDecay = 60.0f, pCurve = 0.4f;

    float fmAmt = 0.0f, fmRatio = 1.0f, fmDecay = 60.0f, pmAmt = 0.0f;

    float subLevel = 0.4f; int subMult = 0; float subDecay = 350.0f;

    float punchLevel = 0.35f, punchTone = 2500.0f, punchDecay = 10.0f, punchNoise = 0.5f;

    float rbLevel = 0.7f, rbDecay = 280.0f, rbPDecay = 110.0f;
    ColourLayer col[kNumColours] = {
        { 50.0f,  0.55f, 1.0f, 0.0f }, { 95.0f,  0.40f, 1.4f, 0.0f },
        { 145.0f, 0.30f, 1.8f, 0.0f }, { 215.0f, 0.22f, 2.0f, 0.0f },
        { 320.0f, 0.12f, 2.2f, 0.0f }, { 480.0f, 0.08f, 2.4f, 0.0f } };

    float distDrive = 0.2f, distMix = 1.0f, satAmt = 0.3f, clipDrive = 0.0f, clipCeil = 1.0f;
};
}
