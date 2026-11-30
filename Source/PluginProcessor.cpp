#include "PluginProcessor.h"
#include "PluginEditor.h"

MCKProcessor::MCKProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MCKRainbowKick", mck::createLayout()),
      presets (apvts)
{
    for (auto* param : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
            apvts.addParameterListener (withId->paramID, this);
}

MCKProcessor::~MCKProcessor()
{
    for (auto* param : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
            apvts.removeParameterListener (withId->paramID, this);
}

void MCKProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (auto& v : voices) v.kill();
    fx.reset();
    lastWave = -1;
}

bool MCKProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MCKProcessor::updateWaveTable (const mck::Params& p)
{
    bool changed = (p.wave != lastWave);
    for (int k = 0; k < mck::kNumHarmonics; ++k)
        if (p.harm[k] != lastHarm[k]) changed = true;
    if (! changed) return;
    wavetable.build (p.wave, p.harm);
    lastWave = p.wave;
    for (int k = 0; k < mck::kNumHarmonics; ++k) lastHarm[k] = p.harm[k];
}

void MCKProcessor::handleMidi (const juce::MidiMessage& m, const mck::Params& p, const mck::BlockCoefs& c)
{
    if (m.isNoteOn())
    {
        if (p.choke)
            for (auto& v : voices) v.fastRelease (c);

        mck::KickVoice* target = nullptr;
        for (auto& v : voices)
            if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices) if (v.order < target->order) target = &v;
        }
        target->order = ++voiceCounter;
        target->start (m.getNoteNumber(), m.getFloatVelocity(), p);
    }
    else if (m.isNoteOff())
    {
        for (auto& v : voices)
            if (v.isActive() && v.note == m.getNoteNumber()) v.noteOff (c, p);
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) v.fastRelease (c);
    }
}

void MCKProcessor::renderRange (float* dst, int start, int n, const mck::Params& p,
                                const mck::BlockCoefs& c, const mck::FxSettings& fxs)
{
    float tmp[512];
    while (n > 0)
    {
        const int chunk = std::min (n, 512);
        std::fill (tmp, tmp + chunk, 0.0f);
        bool any = false;
        for (auto& v : voices)
            if (v.isActive()) { v.render (tmp, chunk, p, c, wavetable); any = true; }

        float* out = dst + start;
        if (any)
            for (int i = 0; i < chunk; ++i) out[i] = fx.process (tmp[i], fxs) * p.master;
        else
            std::fill (out, out + chunk, 0.0f);

        start += chunk;
        n -= chunk;
    }
}

void MCKProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    buffer.clear();
    if (numCh == 0 || numSamples == 0) return;

    const auto p = mck::readParams (apvts);
    updateWaveTable (p);
    const auto c = mck::makeBlockCoefs (p, sampleRate);
    const auto fxs = mck::makeFx (p, sampleRate);
    float* left = buffer.getWritePointer (0);

    int pos = 0;
    for (const auto metadata : midi)
    {
        const int evPos = juce::jlimit (pos, numSamples, metadata.samplePosition);
        if (evPos > pos) { renderRange (left, pos, evPos - pos, p, c, fxs); pos = evPos; }
        handleMidi (metadata.getMessage(), p, c);
    }
    if (pos < numSamples) renderRange (left, pos, numSamples - pos, p, c, fxs);

    for (int ch = 1; ch < numCh; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
}

juce::AudioProcessorEditor* MCKProcessor::createEditor() { return new MCKEditor (*this); }

void MCKProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("presetName", presets.currentName, nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MCKProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType().toString()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            presets.currentName = apvts.state.getProperty ("presetName", "Init Kick").toString();
            ++changeCounter;
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MCKProcessor(); }
