#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace morass::gui
{
/** Dark, modern look with arc-style rotary knobs. */
class MorassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MorassLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, bg);
        setColour (juce::Slider::textBoxTextColourId,        text);
        setColour (juce::Slider::textBoxOutlineColourId,     juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId,                text);
        setColour (juce::ComboBox::backgroundColourId,       panel);
        setColour (juce::ComboBox::textColourId,             text);
        setColour (juce::ComboBox::outlineColourId,          accent.withAlpha (0.4f));
        setColour (juce::PopupMenu::backgroundColourId,      panel);
        setColour (juce::TextButton::buttonColourId,         panel);
        setColour (juce::TextButton::textColourOffId,        text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const auto lineW  = radius * 0.16f;
        const auto arcR   = radius - lineW * 0.5f;
        const auto angle  = startAngle + sliderPos * (endAngle - startAngle);

        // Track
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (panel.brighter (0.1f));
        g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        // Value arc
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        // Pointer
        juce::Point<float> tip (centre.x + arcR * std::cos (angle - juce::MathConstants<float>::halfPi),
                                centre.y + arcR * std::sin (angle - juce::MathConstants<float>::halfPi));
        g.setColour (text);
        g.fillEllipse (juce::Rectangle<float> (lineW, lineW).withCentre (tip));

        // Hub
        g.setColour (panel.brighter (0.2f));
        g.fillEllipse (juce::Rectangle<float> (radius, radius).withCentre (centre));
    }

    static constexpr juce::uint32 bgHex     = 0xff14171c;
    static constexpr juce::uint32 panelHex  = 0xff232830;
    static constexpr juce::uint32 accentHex = 0xff4cc2ff;
    static constexpr juce::uint32 textHex   = 0xffe6e9ee;

    const juce::Colour bg     { bgHex };
    const juce::Colour panel  { panelHex };
    const juce::Colour accent { accentHex };
    const juce::Colour text   { textHex };
};
} // namespace morass::gui
