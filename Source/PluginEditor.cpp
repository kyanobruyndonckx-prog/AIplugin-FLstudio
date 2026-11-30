#include "PluginEditor.h"

using mck::rainbowColour;
using mck::uiFont;

namespace
{
    struct LambdaModalCallback : juce::ModalComponentManager::Callback
    {
        explicit LambdaModalCallback (std::function<void (int)> f) : fn (std::move (f)) {}
        void modalStateFinished (int result) override { if (fn) fn (result); }
        std::function<void (int)> fn;
    };

    constexpr int kKnobW = 70, kKnobH = 80;
}

//==============================================================================
MainPanel::MainPanel (MCKProcessor& p) : processor (p), apvts (p.apvts), pm (p.presets)
{
    setLookAndFeel (&laf);

    const auto C = [] (int i) { return rainbowColour (i); };
    const juce::Colour pink (0xffff5fc8), cyan (0xff3be8ff);

    // ---- panels -------------------------------------------------------------
    addPanel ("OSCILLATOR  /  PITCH ENVELOPE", { 500, 80, 372, 210 }, C (0));
    addPanel ("AMPLITUDE  /  KICK LENGTH",     { 882, 80, 308, 210 }, C (1));
    addPanel ("FM  /  PHASE MOD",              { 10, 298, 236, 190 }, C (2));
    addPanel ("SUB LAYER",                     { 256, 298, 172, 190 }, C (3));
    addPanel ("PUNCH LAYER",                   { 438, 298, 252, 190 }, C (4));
    addPanel ("CUSTOM WAVEFORM  (harmonics 1-8, used when Waveform = Custom)", { 700, 298, 490, 190 }, C (5));
    addPanel ("RAINBOW KICK LAYERS  -  mix the colours to build your kick", { 10, 496, 1180, 206 }, pink);
    addPanel ("DISTORTION  /  SATURATION  /  CLIPPER", { 10, 710, 1180, 98 }, cyan);

    // ---- oscillator / amp knobs ---------------------------------------------
    addKnob ("freq", "FREQUENCY", C (0));      addKnob ("oscLevel", "OSC LEVEL", C (0));
    addKnob ("pitchStart", "PITCH START", C (1)); addKnob ("pitchDecay", "PITCH DECAY", C (1));
    addKnob ("pitchCurve", "PITCH CURVE", C (2));
    addKnob ("rootNote", "ROOT NOTE", C (3));

    addKnob ("length", "LENGTH", C (1));       addKnob ("ampAttack", "ATTACK", C (2));
    addKnob ("ampDecay", "DECAY", C (3));      addKnob ("ampRelease", "RELEASE", C (4));
    addKnob ("velSens", "VELOCITY", C (5));

    addKnob ("fmAmount", "FM AMOUNT", C (2));  addKnob ("fmRatio", "FM RATIO", C (3));
    addKnob ("fmDecay", "FM DECAY", C (4));    addKnob ("pmAmount", "PHASE MOD", C (5));

    addKnob ("subLevel", "SUB LEVEL", C (3));  addKnob ("subDecay", "SUB DECAY", C (4));

    addKnob ("punchLevel", "PUNCH", C (4));    addKnob ("punchTone", "TONE", C (5));
    addKnob ("punchDecay", "DECAY", C (0));    addKnob ("punchNoise", "NOISE MIX", C (1));

    // ---- rainbow layers -------------------------------------------------------
    for (int i = 0; i < mck::kNumColours; ++i)
    {
        const juce::String id (mck::colourNames[(size_t) i]);
        addKnob (id + "Freq", "FREQ", C (i));  addKnob (id + "Vol", "VOLUME", C (i));
        addKnob (id + "Pitch", "PITCH", C (i)); addKnob (id + "Dist", "DIST", C (i));
    }
    addKnob ("rbLevel", "RAINBOW MIX", pink);
    addKnob ("rbDecay", "RB DECAY", pink);
    addKnob ("rbPitchDecay", "RB PITCH DEC", pink);

    // ---- master FX ------------------------------------------------------------
    addKnob ("distDrive", "DISTORTION", cyan);  addKnob ("distMix", "DIST MIX", cyan);
    addKnob ("satAmount", "SATURATION", cyan);  addKnob ("clipDrive", "CLIP DRIVE", cyan);
    addKnob ("clipCeiling", "CLIP CEILING", cyan);

    addKnob ("master", "MASTER", juce::Colours::white);

    // ---- combos / toggles -------------------------------------------------------
    if (auto* wp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("oscWave")))
        waveBox.addItemList (wp->choices, 1);
    if (auto* sp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("subMult")))
        subBox.addItemList (sp->choices, 1);
    addAndMakeVisible (waveBox);
    addAndMakeVisible (subBox);
    waveAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "oscWave", waveBox);
    subAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "subMult", subBox);

    for (auto* b : { &keyTrackBtn, &oneShotBtn, &chokeBtn }) addAndMakeVisible (*b);
    keyAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "keyTrack", keyTrackBtn);
    oneAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "oneShot", oneShotBtn);
    chokeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "choke", chokeBtn);

    addCaption ("WAVEFORM", { 512, 182, 120, 14 }, C (0));
    addCaption ("SUB FREQUENCY", { 264, 398, 120, 14 }, C (3));

    // ---- harmonic sliders ---------------------------------------------------------
    for (int k = 0; k < mck::kNumHarmonics; ++k)
    {
        auto* s = harmSliders.add (new juce::Slider (juce::Slider::LinearVertical, juce::Slider::TextBoxBelow));
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
        s->setColour (juce::Slider::trackColourId, C (k % 6));
        s->setColour (juce::Slider::thumbColourId, juce::Colours::white);
        addAndMakeVisible (s);
        harmAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            apvts, "harm" + juce::String (k + 1), *s));

        auto* l = harmLabels.add (new juce::Label());
        l->setText ("H" + juce::String (k + 1), juce::dontSendNotification);
        l->setJustificationType (juce::Justification::centred);
        l->setFont (uiFont (11.0f, true));
        l->setColour (juce::Label::textColourId, C (k % 6));
        addAndMakeVisible (l);
    }

    // ---- waveform display -----------------------------------------------------------
    addAndMakeVisible (display);

    // ---- preset bar -------------------------------------------------------------------
    addAndMakeVisible (presetBox);
    presetBox.setTextWhenNothingSelected ("Select preset...");
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &deleteBtn }) addAndMakeVisible (*b);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1000)
        {
            const int idx = id - 1000;
            if (idx < userNames.size()) pm.loadUser (userNames[idx]);
        }
        else if (id >= 1)
            pm.loadFactory (id - 1);
        updatePreview();
    };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    saveBtn.onClick = [this] { showSaveDialog(); };
    deleteBtn.onClick = [this] { showDeleteDialog(); };
    saveBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1f6b3a));
    deleteBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff6b1f2a));
    rebuildPresetMenu();

    setSize (baseW, baseH);
    updatePreview();
    startTimerHz (20);
}

MainPanel::~MainPanel()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MainPanel::addPanel (const juce::String& title, juce::Rectangle<int> r, juce::Colour c)
{
    panels.push_back ({ title, r, c });
}

void MainPanel::addCaption (const juce::String& text, juce::Rectangle<int> r, juce::Colour c)
{
    captions.push_back ({ text, r, c });
}

void MainPanel::addKnob (const juce::String& id, const juce::String& label, juce::Colour c)
{
    auto* k = knobList.add (new mck::KnobComp (apvts, id, label, c));
    knobMap[id] = k;
    addAndMakeVisible (k);
}

void MainPanel::put (const juce::String& id, int x, int y)
{
    auto it = knobMap.find (id);
    jassert (it != knobMap.end());
    if (it != knobMap.end()) it->second->setBounds (x, y, kKnobW, kKnobH);
}

//==============================================================================
void MainPanel::resized()
{
    display.setBounds (10, 80, 480, 210);

    // oscillator panel
    const char* osc[] = { "freq", "oscLevel", "pitchStart", "pitchDecay", "pitchCurve" };
    for (int i = 0; i < 5; ++i) put (osc[i], 508 + i * 72, 104);
    waveBox.setBounds (512, 198, 120, 26);
    keyTrackBtn.setBounds (648, 198, 120, 26);
    put ("rootNote", 794, 186);

    // amplitude panel
    const char* amp[] = { "length", "ampAttack", "ampDecay", "ampRelease" };
    for (int i = 0; i < 4; ++i) put (amp[i], 890 + i * 74, 104);
    put ("velSens", 890, 186);
    oneShotBtn.setBounds (980, 196, 130, 24);
    chokeBtn.setBounds (980, 224, 130, 24);

    // FM / PM
    put ("fmAmount", 18, 322); put ("fmRatio", 90, 322); put ("fmDecay", 162, 322);
    put ("pmAmount", 18, 402);

    // sub
    put ("subLevel", 264, 322); put ("subDecay", 336, 322);
    subBox.setBounds (264, 414, 100, 26);

    // punch
    put ("punchLevel", 446, 322); put ("punchTone", 518, 322); put ("punchDecay", 590, 322);
    put ("punchNoise", 446, 402);

    // harmonics
    for (int k = 0; k < mck::kNumHarmonics; ++k)
    {
        const int x = 712 + k * 59;
        harmLabels[k]->setBounds (x, 322, 52, 14);
        harmSliders[k]->setBounds (x, 336, 52, 146);
    }

    // rainbow strips
    for (int i = 0; i < mck::kNumColours; ++i)
    {
        const juce::String id (mck::colourNames[(size_t) i]);
        const int x = 20 + i * 162;
        put (id + "Freq", x, 540);  put (id + "Vol", x + 72, 540);
        put (id + "Pitch", x, 618); put (id + "Dist", x + 72, 618);
    }
    put ("rbLevel", 1004, 540); put ("rbDecay", 1076, 540); put ("rbPitchDecay", 1004, 618);

    // master effects
    const char* fxIds[] = { "distDrive", "distMix", "satAmount", "clipDrive", "clipCeiling" };
    for (int i = 0; i < 5; ++i) put (fxIds[i], 330 + i * 100, 726);

    // master volume (header)
    if (auto it = knobMap.find ("master"); it != knobMap.end())
        it->second->setBounds (1112, -2, 76, 80);

    // preset bar
    prevBtn.setBounds (600, 20, 30, 30);
    presetBox.setBounds (634, 20, 240, 30);
    nextBtn.setBounds (878, 20, 30, 30);
    saveBtn.setBounds (920, 20, 76, 30);
    deleteBtn.setBounds (1000, 20, 76, 30);
}

void MainPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0e0e14));

    auto rainbowGrad = [] (float x0, float x1)
    {
        juce::ColourGradient grad (rainbowColour (0), x0, 0.0f, rainbowColour (5), x1, 0.0f, false);
        for (int i = 1; i < 5; ++i) grad.addColour ((double) i / 5.0, rainbowColour (i));
        return grad;
    };

    // top rainbow bar
    g.setGradientFill (rainbowGrad (0.0f, (float) baseW));
    g.fillRect (0, 0, baseW, 4);

    // title
    g.setGradientFill (rainbowGrad (20.0f, 560.0f));
    g.setFont (uiFont (31.0f, true));
    g.drawText ("MCK RAINBOW KICK ENGINE", 20, 8, 570, 38, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.setFont (uiFont (13.0f));
    g.drawText ("Developer: MCK   |   Uptempo rainbow kick synthesizer", 22, 46, 560, 18, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.setFont (uiFont (11.0f, true));
    g.drawText ("PRESET", 600, 5, 100, 14, juce::Justification::left);

    for (auto& p : panels)
    {
        g.setColour (juce::Colour (0xff15151e));
        g.fillRoundedRectangle (p.r.toFloat(), 8.0f);
        g.setColour (p.c.withAlpha (0.35f));
        g.drawRoundedRectangle (p.r.toFloat().reduced (0.5f), 8.0f, 1.0f);
        g.setColour (p.c);
        g.setFont (uiFont (11.5f, true));
        g.drawText (p.title, p.r.getX() + 10, p.r.getY() + 5, p.r.getWidth() - 20, 16, juce::Justification::left);
    }

    // rainbow colour strips
    static const char* names[] = { "RED", "ORANGE", "YELLOW", "GREEN", "BLUE", "PURPLE" };
    for (int i = 0; i < mck::kNumColours; ++i)
    {
        const juce::Rectangle<float> r ((float) (16 + i * 162), 522.0f, 154.0f, 176.0f);
        g.setColour (rainbowColour (i).withAlpha (0.07f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (rainbowColour (i).withAlpha (0.55f));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
        g.setFont (uiFont (13.0f, true));
        g.setColour (rainbowColour (i));
        g.drawText (names[i], r.toNearestInt().withHeight (18).translated (0, 2), juce::Justification::centred);
    }
    g.setColour (juce::Colour (0xffff5fc8));
    g.setFont (uiFont (12.0f, true));
    g.drawText ("RAINBOW MASTER", 1000, 522, 170, 16, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.setFont (uiFont (10.5f));
    g.drawFittedText ("FREQ = resting Hz of the layer.  PITCH = how many octaves it sweeps down from. "
                      "VOLUME + DIST per colour.",
                      1000, 640, 180, 56, juce::Justification::topLeft, 4);

    for (auto& c : captions)
    {
        g.setColour (c.c);
        g.setFont (uiFont (11.0f, true));
        g.drawText (c.text, c.r, juce::Justification::left);
    }
}

//==============================================================================
void MainPanel::timerCallback()
{
    const int cnt = processor.changeCounter.load();
    if (cnt != lastCounter) updatePreview();
}

void MainPanel::updatePreview()
{
    lastCounter = processor.changeCounter.load();
    const auto p = mck::readParams (apvts);
    std::vector<float> out;
    mck::renderPreview (p, 44100.0, out);
    display.setData (std::move (out), 44100.0);
    deleteBtn.setEnabled (presetBox.getSelectedId() >= 1000);
}

void MainPanel::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    presetIds.clear();

    presetBox.addSectionHeading ("Factory Presets");
    int id = 1;
    for (auto& f : pm.getFactory()) { presetBox.addItem (f.name, id); presetIds.push_back (id); ++id; }

    userNames = pm.getUserNames();
    if (userNames.size() > 0)
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("My Presets");
        int uid = 1000;
        for (auto& n : userNames) { presetBox.addItem (n, uid); presetIds.push_back (uid); ++uid; }
    }

    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemText (i) == pm.currentName)
        {
            presetBox.setSelectedItemIndex (i, juce::dontSendNotification);
            break;
        }
    deleteBtn.setEnabled (presetBox.getSelectedId() >= 1000);
}

void MainPanel::stepPreset (int dir)
{
    if (presetIds.empty()) return;
    int pos = 0;
    const int cur = presetBox.getSelectedId();
    for (size_t i = 0; i < presetIds.size(); ++i) if (presetIds[i] == cur) pos = (int) i;
    if (cur == 0) pos = dir > 0 ? -1 : 0;
    const int n = (int) presetIds.size();
    pos = ((pos + dir) % n + n) % n;
    presetBox.setSelectedId (presetIds[(size_t) pos], juce::sendNotificationSync);
}

void MainPanel::showSaveDialog()
{
    auto* w = new juce::AlertWindow ("Save Preset", "Give your rainbow kick a name:",
                                     juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", pm.currentName, "Preset name:");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<MainPanel> safe (this);
    w->enterModalState (true, new LambdaModalCallback ([safe, w] (int result)
    {
        if (result == 1 && safe != nullptr)
        {
            const auto name = w->getTextEditorContents ("name").trim();
            if (name.isNotEmpty()) safe->doSave (name);
        }
    }), true);
}

void MainPanel::doSave (const juce::String& name)
{
    if (pm.saveUser (name))
        rebuildPresetMenu();
}

void MainPanel::showDeleteDialog()
{
    const int id = presetBox.getSelectedId();
    if (id < 1000 || (id - 1000) >= userNames.size()) return;
    const auto name = userNames[id - 1000];

    auto* w = new juce::AlertWindow ("Delete Preset", "Delete \"" + name + "\"? This cannot be undone.",
                                     juce::MessageBoxIconType::WarningIcon);
    w->addButton ("Delete", 1);
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<MainPanel> safe (this);
    w->enterModalState (true, new LambdaModalCallback ([safe, name] (int result)
    {
        if (result == 1 && safe != nullptr)
        {
            safe->pm.deleteUser (name);
            safe->pm.currentName = "Init Kick";
            safe->rebuildPresetMenu();
        }
    }), true);
}

//==============================================================================
MCKEditor::MCKEditor (MCKProcessor& p) : juce::AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (600, 408, 1800, 1224);
    getConstrainer()->setFixedAspectRatio ((double) MainPanel::baseW / (double) MainPanel::baseH);
    setSize (1020, 694);
}

void MCKEditor::resized()
{
    panel.setBounds (0, 0, MainPanel::baseW, MainPanel::baseH);
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) MainPanel::baseW));
}
