#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>
#include "Parameters.h"

namespace mck
{
inline juce::Font uiFont (float h, bool bold = false)
{
    juce::Font f { juce::FontOptions (h) };
    return bold ? f.boldened() : f;
}

//==============================================================================
class RainbowLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RainbowLookAndFeel()
    {
        const juce::Colour white = juce::Colours::white;
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff0e0e14));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1c1c26));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3a4a));
        setColour (juce::ComboBox::textColourId, white);
        setColour (juce::ComboBox::arrowColourId, white);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1c26));
        setColour (juce::PopupMenu::textColourId, white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff4a2a7a));
        setColour (juce::PopupMenu::highlightedTextColourId, white);
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff24243a));
        setColour (juce::TextButton::textColourOffId, white);
        setColour (juce::ToggleButton::textColourId, white);
        setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff3bff6a));
        setColour (juce::ToggleButton::tickDisabledColourId, juce::Colours::grey);
        setColour (juce::Slider::textBoxTextColourId, white);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::backgroundColourId, juce::Colour (0xff2a2a35));
        setColour (juce::Label::textColourId, white);
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff1c1c26));
        setColour (juce::AlertWindow::textColourId, white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float lineW = radius * 0.2f;
        const float arcR = radius - lineW * 0.5f;
        const auto colour = slider.findColour (juce::Slider::rotarySliderFillColourId);

        juce::Path bg;
        bg.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff2a2a35));
        g.strokePath (bg, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (pos > 0.001f)
        {
            juce::Path val;
            val.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
            g.setColour (colour);
            g.strokePath (val, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float kr = radius - lineW * 1.7f;
        g.setColour (juce::Colour (0xff15151c));
        g.fillEllipse (centre.x - kr, centre.y - kr, kr * 2.0f, kr * 2.0f);
        g.setColour (colour.withAlpha (0.35f));
        g.drawEllipse (centre.x - kr, centre.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRectangle (-1.5f, -kr, 3.0f, kr * 0.55f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
        g.setColour (juce::Colours::white);
        g.fillPath (pointer);
    }
};

//==============================================================================
class KnobComp : public juce::Component
{
public:
    KnobComp (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
              const juce::String& text, juce::Colour colour)
        : attachment (state, paramID, slider)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 15);
        slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                    juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (uiFont (11.5f, true));
        label.setColour (juce::Label::textColourId, colour.brighter (0.2f));
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);
    }

    void resized() override
    {
        label.setBounds (0, 0, getWidth(), 13);
        slider.setBounds (0, 12, getWidth(), getHeight() - 12);
    }

private:
    juce::Slider slider;
    juce::Label label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

//==============================================================================
// Shows what one kick note looks like with the current settings
class WaveDisplay : public juce::Component
{
public:
    void setData (std::vector<float>&& d, double sampleRate)
    {
        data = std::move (d);
        totalMs = data.empty() ? 0.0 : (double) data.size() / sampleRate * 1000.0;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0b0b11));
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (juce::Colour (0xff2a2a38));
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.setFont (uiFont (11.0f, true));
        g.drawText ("KICK WAVEFORM PREVIEW", 12, 4, 250, 14, juce::Justification::left);

        auto area = b.reduced (10.0f, 22.0f);
        const float cy = area.getCentreY(), halfH = area.getHeight() * 0.5f;

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawHorizontalLine ((int) cy, area.getX(), area.getRight());
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) (cy - halfH * 0.5f), area.getX(), area.getRight());
        g.drawHorizontalLine ((int) (cy + halfH * 0.5f), area.getX(), area.getRight());

        if (data.size() < 2 || totalMs <= 0.0) return;

        const double step = totalMs > 900.0 ? 200.0 : 100.0;
        g.setFont (uiFont (10.0f));
        for (double ms = 0.0; ms < totalMs; ms += step)
        {
            const float x = area.getX() + (float) (ms / totalMs) * area.getWidth();
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.4f));
            g.drawText (juce::String ((int) ms) + " ms", (int) x + 2, (int) area.getBottom() + 2, 50, 12,
                        juce::Justification::left);
        }

        const int w = std::max (2, (int) area.getWidth());
        const size_t n = data.size();
        std::vector<float> mx ((size_t) w), mn ((size_t) w);
        for (int px = 0; px < w; ++px)
        {
            const size_t s0 = (size_t) px * n / (size_t) w;
            const size_t s1 = std::max (s0 + 1, (size_t) (px + 1) * n / (size_t) w);
            float hi = -2.0f, lo = 2.0f;
            for (size_t i = s0; i < s1 && i < n; ++i) { hi = std::max (hi, data[i]); lo = std::min (lo, data[i]); }
            mx[(size_t) px] = hi; mn[(size_t) px] = lo;
        }

        auto yOf = [&] (float v) { return cy - juce::jlimit (-1.1f, 1.1f, v) / 1.1f * halfH; };
        juce::Path path;
        path.startNewSubPath (area.getX(), yOf (mx[0]));
        for (int px = 1; px < w; ++px) path.lineTo (area.getX() + (float) px, yOf (mx[(size_t) px]));
        for (int px = w - 1; px >= 0; --px) path.lineTo (area.getX() + (float) px, yOf (mn[(size_t) px]));
        path.closeSubPath();

        juce::ColourGradient grad (rainbowColour (0), area.getX(), 0.0f, rainbowColour (5), area.getRight(), 0.0f, false);
        for (int i = 1; i < 5; ++i) grad.addColour ((double) i / 5.0, rainbowColour (i));
        g.setGradientFill (grad);
        g.setOpacity (0.9f);
        g.fillPath (path);
        g.setGradientFill (grad);
        g.strokePath (path, juce::PathStrokeType (1.0f));
    }

private:
    std::vector<float> data;
    double totalMs = 0.0;
};
}
