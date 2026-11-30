#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>
#include <utility>

// Factory presets + user presets saved as .mckpreset files in
//   %APPDATA%\MCK\RainbowKickEngine\Presets
class PresetManager
{
public:
    using Values = std::vector<std::pair<juce::String, float>>;
    struct Factory { juce::String name; Values values; };

    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s) { buildFactory(); }

    juce::String currentName { "Init Kick" };

    const std::vector<Factory>& getFactory() const { return factory; }

    static juce::File getUserDir()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("MCK").getChildFile ("RainbowKickEngine").getChildFile ("Presets");
        dir.createDirectory();
        return dir;
    }

    juce::StringArray getUserNames() const
    {
        auto files = getUserDir().findChildFiles (juce::File::findFiles, false, "*.mckpreset");
        juce::StringArray names;
        for (auto& f : files) names.add (f.getFileNameWithoutExtension());
        names.sort (true);
        return names;
    }

    bool saveUser (const juce::String& rawName)
    {
        const auto name = juce::File::createLegalFileName (rawName.trim());
        if (name.isEmpty()) return false;
        apvts.state.setProperty ("presetName", name, nullptr);
        auto xml = apvts.copyState().createXml();
        if (xml == nullptr) return false;
        if (! xml->writeTo (getUserDir().getChildFile (name + ".mckpreset"))) return false;
        currentName = name;
        return true;
    }

    bool loadUser (const juce::String& name)
    {
        auto xml = juce::parseXML (getUserDir().getChildFile (name + ".mckpreset"));
        if (xml == nullptr || ! xml->hasTagName (apvts.state.getType().toString())) return false;
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        currentName = name;
        apvts.state.setProperty ("presetName", name, nullptr);
        return true;
    }

    bool deleteUser (const juce::String& name)
    {
        return getUserDir().getChildFile (name + ".mckpreset").deleteFile();
    }

    void loadFactory (int index)
    {
        if (index < 0 || index >= (int) factory.size()) return;
        for (auto* param : apvts.processor.getParameters())      // start from defaults
            param->setValueNotifyingHost (param->getDefaultValue());
        for (auto& kv : factory[(size_t) index].values)
            if (auto* param = apvts.getParameter (kv.first))
                param->setValueNotifyingHost (param->convertTo0to1 (kv.second));
        currentName = factory[(size_t) index].name;
        apvts.state.setProperty ("presetName", currentName, nullptr);
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Factory> factory;

    void add (const char* name, Values v) { factory.push_back ({ juce::String (name), std::move (v) }); }

    void buildFactory()
    {
        add ("Init Kick", {});

        add ("Classic Rainbow", {
            { "length", 520.0f }, { "ampDecay", 460.0f }, { "pitchStart", 520.0f }, { "pitchDecay", 55.0f },
            { "pitchCurve", 0.5f }, { "freq", 49.0f }, { "subLevel", 0.35f }, { "punchLevel", 0.3f },
            { "rbLevel", 0.8f }, { "rbDecay", 300.0f }, { "rbPitchDecay", 120.0f },
            { "distDrive", 0.25f }, { "satAmount", 0.35f } });

        add ("Hard Rainbow", {
            { "length", 480.0f }, { "ampDecay", 380.0f }, { "pitchStart", 900.0f }, { "pitchDecay", 45.0f },
            { "pitchCurve", 0.6f }, { "freq", 52.0f }, { "fmAmount", 0.25f }, { "fmRatio", 2.0f },
            { "fmDecay", 25.0f }, { "subLevel", 0.3f }, { "punchLevel", 0.6f }, { "punchTone", 3500.0f },
            { "rbLevel", 1.0f }, { "redVol", 0.7f }, { "orangeVol", 0.55f }, { "yellowVol", 0.45f },
            { "greenVol", 0.4f }, { "blueVol", 0.3f }, { "purpleVol", 0.22f },
            { "redDist", 0.3f }, { "orangeDist", 0.3f }, { "distDrive", 0.55f }, { "satAmount", 0.45f },
            { "clipDrive", 6.0f }, { "clipCeiling", 0.9f } });

        add ("Euphoric Rainbow", {
            { "length", 700.0f }, { "ampDecay", 650.0f }, { "pitchStart", 450.0f }, { "pitchDecay", 110.0f },
            { "pitchCurve", 0.3f }, { "freq", 46.0f }, { "rbLevel", 0.9f }, { "rbDecay", 420.0f },
            { "rbPitchDecay", 200.0f }, { "redVol", 0.6f }, { "orangeVol", 0.5f }, { "yellowVol", 0.45f },
            { "greenVol", 0.4f }, { "blueVol", 0.35f }, { "purpleVol", 0.3f }, { "subLevel", 0.5f },
            { "subDecay", 600.0f }, { "punchLevel", 0.2f }, { "distDrive", 0.12f }, { "satAmount", 0.25f } });

        add ("Short Punch", {
            { "length", 230.0f }, { "ampDecay", 180.0f }, { "pitchStart", 700.0f }, { "pitchDecay", 30.0f },
            { "pitchCurve", 0.6f }, { "freq", 58.0f }, { "subLevel", 0.25f }, { "subDecay", 180.0f },
            { "punchLevel", 0.8f }, { "punchDecay", 8.0f }, { "rbLevel", 0.4f }, { "rbDecay", 120.0f },
            { "rbPitchDecay", 50.0f }, { "distDrive", 0.3f }, { "clipDrive", 3.0f } });

        add ("Gabber Dirty", {
            { "length", 380.0f }, { "ampDecay", 300.0f }, { "pitchStart", 1400.0f }, { "pitchDecay", 35.0f },
            { "pitchCurve", 0.7f }, { "freq", 62.0f }, { "fmAmount", 0.35f }, { "fmRatio", 1.5f },
            { "fmDecay", 40.0f }, { "pmAmount", 0.3f }, { "distDrive", 0.8f }, { "satAmount", 0.6f },
            { "clipDrive", 12.0f }, { "clipCeiling", 0.8f }, { "rbLevel", 0.6f }, { "redDist", 0.6f },
            { "orangeDist", 0.5f }, { "punchLevel", 0.5f }, { "subLevel", 0.2f } });

        add ("Sub Boom", {
            { "length", 800.0f }, { "ampDecay", 750.0f }, { "pitchStart", 250.0f }, { "pitchDecay", 90.0f },
            { "freq", 42.0f }, { "oscLevel", 0.6f }, { "subLevel", 0.8f }, { "subDecay", 700.0f },
            { "rbLevel", 0.15f }, { "punchLevel", 0.15f }, { "distDrive", 0.05f }, { "satAmount", 0.4f } });

        add ("Harmonic Kick (Custom Wave)", {
            { "oscWave", 4.0f }, { "harm1", 1.0f }, { "harm2", 0.35f }, { "harm3", 0.5f }, { "harm4", 0.15f },
            { "freq", 50.0f }, { "pitchStart", 600.0f }, { "pitchDecay", 50.0f }, { "rbLevel", 0.5f },
            { "satAmount", 0.4f }, { "distDrive", 0.3f } });
    }
};
