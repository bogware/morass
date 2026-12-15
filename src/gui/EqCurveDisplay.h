#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include <cmath>

namespace morass::gui
{
/**
    Interactive EQ display.

    Draws the combined magnitude response of the high-pass + the four EQ bands and
    lets the user drag a node per band to change its frequency (X) and gain (Y).
    The high-pass node sets frequency only. Values are written straight back to the
    APVTS, so the knobs and the curve always stay in sync.
*/
class EqCurveDisplay : public juce::Component
{
public:
    explicit EqCurveDisplay (juce::AudioProcessorValueTreeState& s) : apvts (s)
    {
        nodes = {
            { morass::id::hpFreq,       nullptr,             juce::Colour (0xffb0b8c4) },
            { morass::id::lowShelfFreq, morass::id::lowShelfGain, juce::Colour (0xff35d07f) },
            { morass::id::lowMidFreq,   morass::id::lowMidGain,   juce::Colour (0xffffcc00) },
            { morass::id::presenceFreq, morass::id::presenceGain, juce::Colour (0xff4cc2ff) },
            { morass::id::airFreq,      morass::id::airGain,      juce::Colour (0xffff7ab6) },
        };
    }

    /** Repaints only when a parameter the curve depends on has changed, so an
        idle editor doesn't burn GUI CPU redrawing an unchanging curve. */
    void refresh()
    {
        float sum = 0.0f;
        for (auto* id : { morass::id::hpFreq, morass::id::lowShelfFreq, morass::id::lowShelfGain,
                          morass::id::lowMidFreq, morass::id::lowMidGain, morass::id::lowMidQ,
                          morass::id::presenceFreq, morass::id::presenceGain, morass::id::presenceQ,
                          morass::id::airFreq, morass::id::airGain, morass::id::tilt })
            sum += getVal (id);

        if (sum != lastParamSum)
        {
            lastParamSum = sum;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = plotArea();

        g.setColour (juce::Colour (0xff0d0f12));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

        drawGrid (g, area);

        // --- Build coefficients from the current parameters. ----------------
        const double sr = visSampleRate;
        const auto gainFactor = [] (float dB) { return juce::Decibels::decibelsToGain (dB); };
        using C = juce::dsp::IIR::Coefficients<float>;

        auto hp = C::makeHighPass (sr, getVal (morass::id::hpFreq));
        auto ls = C::makeLowShelf (sr, getVal (morass::id::lowShelfFreq), 0.707f, gainFactor (getVal (morass::id::lowShelfGain)));
        auto lm = C::makePeakFilter (sr, getVal (morass::id::lowMidFreq),   getVal (morass::id::lowMidQ),   gainFactor (getVal (morass::id::lowMidGain)));
        auto pr = C::makePeakFilter (sr, getVal (morass::id::presenceFreq), getVal (morass::id::presenceQ), gainFactor (getVal (morass::id::presenceGain)));
        auto ai = C::makeHighShelf (sr, getVal (morass::id::airFreq), 0.707f, gainFactor (getVal (morass::id::airGain)));
        auto tl = C::makeLowShelf  (sr, 1000.0, 0.5f, gainFactor (-0.5f * getVal (morass::id::tilt)));
        auto th = C::makeHighShelf (sr, 1000.0, 0.5f, gainFactor ( 0.5f * getVal (morass::id::tilt)));

        // --- Trace the combined response. -----------------------------------
        juce::Path curve;
        const int x0 = (int) area.getX();
        const int x1 = (int) area.getRight();
        for (int x = x0; x <= x1; ++x)
        {
            const double f = (double) xToFreq ((float) x);
            const double mag = hp->getMagnitudeForFrequency (f, sr)
                             * ls->getMagnitudeForFrequency (f, sr)
                             * lm->getMagnitudeForFrequency (f, sr)
                             * pr->getMagnitudeForFrequency (f, sr)
                             * ai->getMagnitudeForFrequency (f, sr)
                             * tl->getMagnitudeForFrequency (f, sr)
                             * th->getMagnitudeForFrequency (f, sr);
            const float y = gainToY (juce::jlimit (-maxGain, maxGain,
                                                   (float) juce::Decibels::gainToDecibels (mag)));
            if (x == x0) curve.startNewSubPath ((float) x, y);
            else         curve.lineTo ((float) x, y);
        }

        g.setColour (juce::Colour (0xff4cc2ff));
        g.strokePath (curve, juce::PathStrokeType (2.0f));

        // Soft fill under the curve.
        juce::Path fill = curve;
        fill.lineTo (area.getRight(), gainToY (0.0f));
        fill.lineTo (area.getX(),     gainToY (0.0f));
        fill.closeSubPath();
        g.setColour (juce::Colour (0xff4cc2ff).withAlpha (0.10f));
        g.fillPath (fill);

        // --- Draggable nodes. -----------------------------------------------
        for (const auto& n : nodes)
        {
            const auto p = nodePosition (n);
            g.setColour (n.colour);
            g.fillEllipse (juce::Rectangle<float> (nodeRadius * 2, nodeRadius * 2).withCentre (p));
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.drawEllipse (juce::Rectangle<float> (nodeRadius * 2, nodeRadius * 2).withCentre (p), 1.2f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragIndex = -1;
        float best = nodeRadius * 3.0f;
        for (int i = 0; i < (int) nodes.size(); ++i)
        {
            const float d = nodePosition (nodes[(size_t) i]).getDistanceFrom (e.position);
            if (d < best) { best = d; dragIndex = i; }
        }

        if (dragIndex >= 0)
        {
            const auto& n = nodes[(size_t) dragIndex];
            beginGesture (n.freqId);
            if (n.gainId != nullptr) beginGesture (n.gainId);
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragIndex < 0)
            return;

        const auto& n = nodes[(size_t) dragIndex];
        setVal (n.freqId, xToFreq (juce::jlimit (plotArea().getX(), plotArea().getRight(), e.position.x)));
        if (n.gainId != nullptr)
            setVal (n.gainId, yToGain (juce::jlimit (plotArea().getY(), plotArea().getBottom(), e.position.y)));

        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragIndex >= 0)
        {
            const auto& n = nodes[(size_t) dragIndex];
            endGesture (n.freqId);
            if (n.gainId != nullptr) endGesture (n.gainId);
        }
        dragIndex = -1;
    }

private:
    struct Node { const char* freqId; const char* gainId; juce::Colour colour; };

    float getVal (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    void setVal (const char* id, float plain)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (apvts.getParameterRange (id).convertTo0to1 (plain));
    }

    void beginGesture (const char* id) { if (auto* p = apvts.getParameter (id)) p->beginChangeGesture(); }
    void endGesture   (const char* id) { if (auto* p = apvts.getParameter (id)) p->endChangeGesture(); }

    juce::Rectangle<float> plotArea() const { return getLocalBounds().toFloat().reduced (10.0f); }

    float freqToX (float f) const
    {
        const auto a = plotArea();
        return a.getX() + a.getWidth() * std::log (f / minFreq) / std::log (maxFreq / minFreq);
    }
    float xToFreq (float x) const
    {
        const auto a = plotArea();
        return minFreq * std::pow (maxFreq / minFreq, (x - a.getX()) / a.getWidth());
    }
    float gainToY (float db) const
    {
        const auto a = plotArea();
        return a.getY() + a.getHeight() * (1.0f - (db + maxGain) / (2.0f * maxGain));
    }
    float yToGain (float y) const
    {
        const auto a = plotArea();
        return (1.0f - (y - a.getY()) / a.getHeight()) * 2.0f * maxGain - maxGain;
    }

    juce::Point<float> nodePosition (const Node& n) const
    {
        const float x = freqToX (getVal (n.freqId));
        const float y = (n.gainId != nullptr) ? gainToY (getVal (n.gainId)) : gainToY (0.0f);
        return { x, y };
    }

    void drawGrid (juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = freqToX (f);
            g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        }
        for (float db : { -12.0f, -6.0f, 6.0f, 12.0f })
            g.drawHorizontalLine ((int) gainToY (db), area.getX(), area.getRight());

        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawHorizontalLine ((int) gainToY (0.0f), area.getX(), area.getRight());

        g.setColour (juce::Colours::white.withAlpha (0.30f));
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText ("100", (int) freqToX (100.0f) - 12, (int) area.getBottom() - 14, 24, 12, juce::Justification::centred);
        g.drawText ("1k",  (int) freqToX (1000.0f) - 12, (int) area.getBottom() - 14, 24, 12, juce::Justification::centred);
        g.drawText ("10k", (int) freqToX (10000.0f) - 12, (int) area.getBottom() - 14, 24, 12, juce::Justification::centred);
    }

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Node> nodes;
    int dragIndex = -1;
    float lastParamSum = -1.0e9f;   // forces an initial paint

    static constexpr float minFreq = 20.0f;
    static constexpr float maxFreq = 20000.0f;
    static constexpr float maxGain = 15.0f;
    static constexpr float nodeRadius = 6.0f;
    static constexpr double visSampleRate = 48000.0;
};
} // namespace morass::gui
