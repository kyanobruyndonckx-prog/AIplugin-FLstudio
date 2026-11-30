#pragma once
#include <map>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "UIComponents.h"

//==============================================================================
// The whole interface is laid out on a fixed 1200 x 816 canvas and scaled to the window size.
class MainPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseW = 1200;
    static constexpr int baseH = 816;

    explicit MainPanel (MCKProcessor& p);
    ~MainPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void doSave (const juce::String& name);

private:
    struct PanelInfo   { juce::String title; juce::Rectangle<int> r; juce::Colour c; };
    struct CaptionInfo { juce::String text; juce::Rectangle<int> r; juce::Colour c; };

    void timerCallback() override;
    void addPanel (const juce::String& title, juce::Rectangle<int> r, juce::Colour c);
    void addCaption (const juce::String& text, juce::Rectangle<int> r, juce::Colour c);
    void addKnob (const juce::String& id, const juce::String& label, juce::Colour c);
    void put (const juce::String& id, int x, int y);
    void rebuildPresetMenu();
    void updatePreview();
    void stepPreset (int dir);
    void showSaveDialog();
    void showDeleteDialog();
    void styleToggle (juce::ToggleButton& b, juce::Colour c);

    mck::RainbowLookAndFeel laf;
    MCKProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;
    PresetManager& pm;

    std::vector<PanelInfo> panels;
    std::vector<CaptionInfo> captions;

    juce::OwnedArray<mck::KnobComp> knobList;
    std::map<juce::String, mck::KnobComp*> knobMap;

    mck::WaveDisplay display;

    juce::ComboBox waveBox, subBox, presetBox;
    juce::ToggleButton keyTrackBtn { "Key Track" }, oneShotBtn { "One-Shot" }, chokeBtn { "Choke" };
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" }, deleteBtn { "DELETE" };

    juce::OwnedArray<juce::Slider> harmSliders;
    juce::OwnedArray<juce::Label> harmLabels;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAtt, subAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> keyAtt, oneAtt, chokeAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> harmAtt;

    std::vector<int> presetIds;
    juce::StringArray userNames;
    int lastCounter = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

//==============================================================================
class MCKEditor : public juce::AudioProcessorEditor
{
public:
    explicit MCKEditor (MCKProcessor&);
    void resized() override;

private:
    MainPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MCKEditor)
};
