#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "Params.h"

namespace mck
{
inline float fastTanh (float x) noexcept
{
    x = juce::jlimit (-3.0f, 3.0f, x);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

//==============================================================================
struct SineTable
{
    static constexpr int size = 2048;
    std::array<float, size + 1> t {};
    SineTable()
    {
        for (int i = 0; i <= size; ++i)
            t[(size_t) i] = (float) std::sin (juce::MathConstants<double>::twoPi * (double) i / (double) size);
    }
    float lookup (float phase) const noexcept   // phase in [0,1]
    {
        const float p = phase * (float) size;
        int ip = (int) p;
        const float f = p - (float) ip;
        ip &= (size - 1);
        return t[(size_t) ip] + f * (t[(size_t) ip + 1] - t[(size_t) ip]);
    }
};
inline const SineTable& sineTable() { static const SineTable s; return s; }

//==============================================================================
struct WaveTable
{
    static constexpr int size = 2048;
    std::array<float, size + 1> data {};

    // wave: 0 sine, 1 triangle, 2 saw, 3 square, 4 custom (8 harmonics)
    void build (int wave, const float* harm)
    {
        const auto& s = sineTable().t;
        float amps[32] = {};
        switch (wave)
        {
            case 0: amps[0] = 1.0f; break;
            case 1: for (int k = 1; k <= 31; k += 2) amps[k - 1] = (((k / 2) % 2) == 0 ? 1.0f : -1.0f) / (float) (k * k); break;
            case 2: for (int k = 1; k <= 24; ++k)    amps[k - 1] = 1.0f / (float) k; break;
            case 3: for (int k = 1; k <= 31; k += 2) amps[k - 1] = 1.0f / (float) k; break;
            default: for (int k = 0; k < kNumHarmonics; ++k) amps[k] = harm[k]; break;
        }
        float peak = 0.0f;
        for (int i = 0; i < size; ++i)
        {
            float v = 0.0f;
            for (int k = 1; k <= 32; ++k)
            {
                const float a = amps[k - 1];
                if (a != 0.0f) v += a * s[(size_t) ((k * i) & (size - 1))];
            }
            data[(size_t) i] = v;
            peak = std::max (peak, std::abs (v));
        }
        data[size] = data[0];
        if (peak > 1.0e-6f) { const float g = 1.0f / peak; for (auto& d : data) d *= g; }
    }

    float lookup (float phase) const noexcept
    {
        const float p = phase * (float) size;
        int ip = (int) p;
        const float f = p - (float) ip;
        ip &= (size - 1);
        return data[(size_t) ip] + f * (data[(size_t) ip + 1] - data[(size_t) ip]);
    }
};

//==============================================================================
// Values that only need to be computed once per audio block
struct BlockCoefs
{
    float invSr = 1.0f / 44100.0f;
    float atkInc = 0, decCoef = 0, relCoef = 0, fastRelCoef = 0;
    float pitchCoef = 0, fmCoef = 0, subCoef = 0, rbCoef = 0, rbPCoef = 0, punchCoef = 0;
    float subMult = 1.0f, lengthSamples = 0, punchF = 0.1f;
    float rbSweep[kNumColours] {}, rbNorm[kNumColours] {}, rbGain[kNumColours] {};
    bool  rbOn[kNumColours] {}, rbDist[kNumColours] {};
};

inline float decay60 (float ms, double sr)   // amplitude reaches -60 dB after "ms"
{
    return std::exp (std::log (0.001f) / (std::max (ms, 0.1f) * 0.001f * (float) sr));
}
inline float timeConst (float ms, double sr) // exp(-t/tau), tau = ms
{
    return std::exp (-1.0f / (std::max (ms, 0.1f) * 0.001f * (float) sr));
}

inline BlockCoefs makeBlockCoefs (const Params& p, double sr)
{
    BlockCoefs c;
    c.invSr = (float) (1.0 / sr);
    c.atkInc = 1.0f / (std::max (p.atk, 0.3f) * 0.001f * (float) sr);
    c.decCoef = decay60 (p.dec, sr);
    c.relCoef = decay60 (p.rel, sr);
    c.fastRelCoef = decay60 (4.0f, sr);
    c.pitchCoef = timeConst (p.pDecay, sr);
    c.fmCoef = timeConst (p.fmDecay, sr);
    c.rbPCoef = timeConst (p.rbPDecay, sr);
    c.subCoef = decay60 (p.subDecay, sr);
    c.rbCoef = decay60 (p.rbDecay, sr);
    c.punchCoef = decay60 (p.punchDecay, sr);
    c.subMult = p.subMult == 0 ? 1.0f : 0.5f;
    c.lengthSamples = p.length * 0.001f * (float) sr;
    const float fc = std::min (p.punchTone, (float) sr / 6.0f);
    c.punchF = 2.0f * std::sin (juce::MathConstants<float>::pi * fc / (float) sr);
    for (int i = 0; i < kNumColours; ++i)
    {
        c.rbOn[i] = p.col[i].vol > 0.0005f;
        c.rbSweep[i] = std::exp2 (p.col[i].sweep);
        c.rbDist[i] = p.col[i].dist > 0.002f;
        c.rbGain[i] = 1.0f + p.col[i].dist * 20.0f;
        c.rbNorm[i] = 1.0f / fastTanh (c.rbGain[i]);
    }
    return c;
}

//==============================================================================
class KickVoice
{
public:
    enum class Stage { Off, Attack, Decay, Release };

    int note = -1;
    std::uint64_t order = 0;

    bool isActive() const noexcept { return stage != Stage::Off; }
    void kill() noexcept { stage = Stage::Off; }
    void seed (juce::int64 s) { rng.setSeed (s); }

    void start (int midiNote, float velocity, const Params& p)
    {
        note = midiNote;
        stage = Stage::Attack; env = 0.0f; samples = 0;
        ph = modPh = subPh = punchPh = 0.0;
        for (auto& x : rbPh) x = 0.0;
        pe = fmE = subE = rbE = rbPE = punchE = 1.0f;
        lastOut = 0.0f; low = band = 0.0f;
        ratio = p.keyTrack ? std::exp2 ((float) (midiNote - p.root) / 12.0f) : 1.0f;
        velGain = 1.0f - p.velSens * (1.0f - velocity);
        relCoefActive = 0.0f;
    }

    void noteOff (const BlockCoefs& c, const Params& p) noexcept
    {
        if (p.oneShot || stage == Stage::Off || stage == Stage::Release) return;
        stage = Stage::Release; relCoefActive = c.relCoef;
    }

    void fastRelease (const BlockCoefs& c) noexcept
    {
        if (stage == Stage::Off) return;
        relCoefActive = (stage == Stage::Release) ? std::min (relCoefActive, c.fastRelCoef) : c.fastRelCoef;
        stage = Stage::Release;
    }

    // Adds this voice's audio into out[0..n)
    void render (float* out, int n, const Params& p, const BlockCoefs& c, const WaveTable& wt) noexcept
    {
        const auto& sine = sineTable();
        const float fEnd = p.freq * ratio, fStart = p.pStart * ratio;
        const bool fmOn = p.fmAmt > 0.0005f, pmOn = p.pmAmt > 0.0005f;
        const bool subOn = p.subLevel > 0.0005f, punchOn = p.punchLevel > 0.0005f;
        float rbBase[kNumColours], rbSw[kNumColours];
        for (int k = 0; k < kNumColours; ++k)
        {
            rbBase[k] = p.col[k].freq * ratio;
            rbSw[k] = rbBase[k] * (c.rbSweep[k] - 1.0f);
        }

        for (int i = 0; i < n; ++i)
        {
            switch (stage)
            {
                case Stage::Attack:  env += c.atkInc; if (env >= 1.0f) { env = 1.0f; stage = Stage::Decay; } break;
                case Stage::Decay:   env *= c.decCoef; if (env < 1.0e-5f) stage = Stage::Off; break;
                case Stage::Release: env *= relCoefActive; if (env < 1.0e-4f) stage = Stage::Off; break;
                default: break;
            }
            if (stage == Stage::Off) return;
            if (stage != Stage::Release && (float) samples >= c.lengthSamples)
            {
                stage = Stage::Release; relCoefActive = c.relCoef;
            }
            ++samples;

            // pitch envelope (blend of a slow and a fast exponential)
            const float shaped = pe * ((1.0f - p.pCurve) + p.pCurve * pe * pe);
            const float fMain = fEnd + (fStart - fEnd) * shaped;
            pe *= c.pitchCoef;

            // FM: modulator changes the carrier's instantaneous frequency
            float inc = fMain * c.invSr;
            if (fmOn)
            {
                modPh += (double) (fMain * p.fmRatio * c.invSr);
                modPh -= std::floor (modPh);
                const float m = sine.lookup ((float) modPh);
                inc *= 1.0f + p.fmAmt * 4.0f * fmE * m;
                fmE *= c.fmCoef;
            }
            ph += (double) inc;
            ph -= std::floor (ph);

            // Phase modulation: oscillator feeds back into its own phase
            float pos = (float) ph;
            if (pmOn) { pos += p.pmAmt * 0.5f * lastOut; pos -= std::floor (pos); }
            const float osc = wt.lookup (pos);
            lastOut = osc;
            float mix = osc * p.oscLevel;

            // Sub layer
            if (subOn)
            {
                subPh += (double) (fEnd * c.subMult * c.invSr);
                subPh -= std::floor (subPh);
                mix += sine.lookup ((float) subPh) * p.subLevel * subE;
                subE *= c.subCoef;
            }

            // Rainbow layers
            float rb = 0.0f;
            for (int k = 0; k < kNumColours; ++k)
            {
                if (! c.rbOn[k]) continue;
                const float f = rbBase[k] + rbSw[k] * rbPE;
                rbPh[k] += (double) (f * c.invSr);
                rbPh[k] -= std::floor (rbPh[k]);
                float s = sine.lookup ((float) rbPh[k]);
                if (c.rbDist[k]) s = fastTanh (s * c.rbGain[k]) * c.rbNorm[k];
                rb += s * p.col[k].vol;
            }
            rbPE *= c.rbPCoef;
            mix += rb * p.rbLevel * rbE;
            rbE *= c.rbCoef;

            // Punch layer (noise through a resonant band-pass + tonal ping)
            float pun = 0.0f;
            if (punchOn)
            {
                const float noise = rng.nextFloat() * 2.0f - 1.0f;
                low += c.punchF * band;
                const float high = noise - low - 0.35f * band;
                band += c.punchF * high;
                punchPh += (double) (p.punchTone * c.invSr);
                punchPh -= std::floor (punchPh);
                const float ping = sine.lookup ((float) punchPh);
                pun = (band * 0.6f * p.punchNoise + ping * (1.0f - p.punchNoise)) * punchE * p.punchLevel;
                punchE *= c.punchCoef;
            }

            out[i] += (mix * env + pun) * velGain;
        }
    }

private:
    Stage stage = Stage::Off;
    float env = 0, relCoefActive = 0, ratio = 1, velGain = 1, lastOut = 0;
    float pe = 1, fmE = 1, subE = 1, rbE = 1, rbPE = 1, punchE = 1, low = 0, band = 0;
    double ph = 0, modPh = 0, subPh = 0, punchPh = 0, rbPh[kNumColours] {};
    std::uint64_t samples = 0;
    juce::Random rng;
};

//==============================================================================
struct FxSettings
{
    float preGain = 0.5f, dGain = 1, dNorm = 1, dMix = 1, sG = 1, sB = 0, sNorm = 1, sMix = 0;
    float cGain = 1, cCeil = 1, dcR = 0.999f;
    bool distOn = false, satOn = false;
};

inline FxSettings makeFx (const Params& p, double sr)
{
    FxSettings s;
    s.distOn = p.distDrive > 0.0005f && p.distMix > 0.0005f;
    s.dGain = 1.0f + p.distDrive * 20.0f;
    s.dNorm = 1.0f / fastTanh (s.dGain);
    s.dMix = p.distMix;
    s.satOn = p.satAmt > 0.0005f;
    s.sG = 1.0f + 4.0f * p.satAmt;
    s.sB = 0.25f * p.satAmt;
    s.sNorm = 1.0f / (fastTanh (s.sG + s.sB) - fastTanh (s.sB));
    s.sMix = std::min (1.0f, p.satAmt * 2.0f);
    s.cGain = std::pow (10.0f, p.clipDrive / 20.0f);
    s.cCeil = std::max (p.clipCeil, 0.05f);
    s.dcR = 1.0f - juce::MathConstants<float>::twoPi * 5.0f / (float) sr;
    return s;
}

class FxChain
{
public:
    void reset() noexcept { x1 = y1 = 0.0f; }
    float process (float x, const FxSettings& s) noexcept
    {
        float y = x * s.preGain;                  // headroom: layers can add up above 0 dB
        if (s.distOn) { const float w = fastTanh (y * s.dGain) * s.dNorm; y += s.dMix * (w - y); }
        if (s.satOn)
        {
            const float w = (fastTanh (y * s.sG + s.sB) - fastTanh (s.sB)) * s.sNorm;
            y += s.sMix * (w - y);
        }
        const float o = y - x1 + s.dcR * y1;      // DC blocker (5 Hz)
        x1 = y; y1 = o; y = o;
        y *= s.cGain;                              // clipper
        y = juce::jlimit (-s.cCeil, s.cCeil, y) / s.cCeil;
        return y;
    }
private:
    float x1 = 0, y1 = 0;
};

// Renders what one note looks like with the current settings (used by the waveform display)
inline void renderPreview (const Params& p, double sr, std::vector<float>& out)
{
    const int total = (int) ((p.length + std::max (p.rel, 40.0f) + 20.0f) * 0.001 * sr);
    out.assign ((size_t) total, 0.0f);
    std::vector<float> tmp ((size_t) total, 0.0f);

    WaveTable wt; wt.build (p.wave, p.harm);
    const auto c = makeBlockCoefs (p, sr);
    const auto fx = makeFx (p, sr);
    KickVoice v; v.seed (1234); v.start (p.root, 1.0f, p);
    FxChain chain;
    v.render (tmp.data(), total, p, c, wt);
    for (int i = 0; i < total; ++i)
        out[(size_t) i] = juce::jlimit (-1.5f, 1.5f, chain.process (tmp[(size_t) i], fx) * p.master);
}
}
