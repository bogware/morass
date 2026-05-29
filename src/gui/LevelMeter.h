#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace morass::gui
{
/**
    A thin vertical meter.

    Two modes:
      - Level: fills from the bottom, range -60..+6 dB, green→amber→red.
      - GainReduction: fills from the top downward, range 0..-24 dB.
*/
class LevelMeter : public juce::Component
{
public:
    enum class Mode { Level, GainReduction };

    explicit LevelMeter (Mode m = Mode::Level) : mode (m) {}

    void setLevelDb (float db)
    {
        if (std::abs (db - levelDb) > 0.05f)
        {
            levelDb = db;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();

        g.setColour (juce::Colour (0xff0d0f12));
        g.fillRoundedRectangle (r, 2.0f);

        if (mode == Mode::Level)
        {
            const float norm = juce::jlimit (0.0f, 1.0f,
                juce::jmap (levelDb, minDb, maxDb, 0.0f, 1.0f));
            auto fill = r.withTop (r.getBottom() - r.getHeight() * norm);

            juce::ColourGradient grad (juce::Colour (0xff35d07f), 0.0f, r.getBottom(),
                                       juce::Colour (0xffff3b30), 0.0f, r.getY(), false);
            grad.addColour (0.7, juce::Colour (0xffffcc00));
            g.setGradientFill (grad);
            g.fillRoundedRectangle (fill, 2.0f);
        }
        else // GainReduction: draw downward from the top.
        {
            const float norm = juce::jlimit (0.0f, 1.0f, levelDb / grRangeDb); // levelDb is negative
            auto fill = r.withBottom (r.getY() + r.getHeight() * norm);
            g.setColour (juce::Colour (0xff4cc2ff));
            g.fillRoundedRectangle (fill, 2.0f);
        }

        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, 1.0f);
    }

private:
    Mode  mode;
    float levelDb = -100.0f;

    static constexpr float minDb = -60.0f;
    static constexpr float maxDb = 6.0f;
    static constexpr float grRangeDb = -24.0f; // full-scale reduction shown
};
} // namespace morass::gui
