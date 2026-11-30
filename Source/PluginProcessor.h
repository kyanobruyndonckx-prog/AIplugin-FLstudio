#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <array>
#include "Parameters.h"
#include "KickEngine.h"
#include "PresetManager.h"

class MCKProcessor : public juce::AudioProcessor,
                     private juce::AudioProcessorValueTreeState::Listener
{
public:
    MCKProcessor();
    ~MCKProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MCK RAINBOW KICK ENGINE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    std::atomic<int> changeCounter { 0 };   // bumps whenever any parameter changes (UI redraws waveform)

private:
    void parameterChanged (const juce::String&, float) override { ++changeCounter; }
    void updateWaveTable (const mck::Params& p);
    void handleMidi (const juce::MidiMessage& m, const mck::Params& p, const mck::BlockCoefs& c);
    void renderRange (float* dst, int start, int n, const mck::Params& p,
                      const mck::BlockCoefs& c, const mck::FxSettings& fxs);

    static constexpr int kNumVoices = 4;
    std::array<mck::KickVoice, kNumVoices> voices;
    std::uint64_t voiceCounter = 0;
    mck::WaveTable wavetable;
    int lastWave = -1;
    float lastHarm[mck::kNumHarmonics] {};
    mck::FxChain fx;
    double sampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MCKProcessor)
};
