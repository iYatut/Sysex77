/*
  ==============================================================================

    FilterControls.h
    Custom programmatic JUCE components for the Filter section.
    No PNG dependencies — all drawing is done via the JUCE Graphics API.

    Components:
      - FiltreControlLookAndFeel  : dark rotary knob with orange gradient arc
      - ButtonFilterLookAndFeel   : rounded toggle button with glow effect
      - SwitchFilter              : 3-state segmented LP / BP / HP selector

    Design tokens: см. Source/Theme.h (Theme::bg / Theme::accent / Theme::line / …).
      Палитра централизована — литералы цвета в этом файле не держим
      (исключение: чистый чёрный drop-shadow).

  ==============================================================================
*/

#pragma once
#include "../JuceLibraryCode/JuceHeader.h"
#include "Theme.h"


//==============================================================================
// FiltreControlLookAndFeel
// Apply to any MidiSlider set to Rotary style.
// Replaces the PNG filmstrip approach with a fully scalable vector knob.
//==============================================================================
class FiltreControlLookAndFeel : public LookAndFeel_V4
{
public:
    FiltreControlLookAndFeel() = default;

    void drawRotarySlider (Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle,
                           Slider& slider) override
    {
        const float cx = x + width  * 0.5f;
        const float cy = y + height * 0.5f;
        const float outerR = jmin (width * 0.5f, height * 0.5f) - 3.0f;

        if (outerR <= 0.0f)
            return;

        const float angle = rotaryStartAngle
                            + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // ── Drop shadow ────────────────────────────────────────────────────
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (Theme::shadow.withAlpha (0.06f * i));
            const float sr = outerR + i * 1.5f;
            g.fillEllipse (cx - sr, cy - sr, sr * 2.0f, sr * 2.0f);
        }

        // ── Outer rim / bezel ──────────────────────────────────────────────
        g.setColour (Theme::bg.darker (0.4f));
        g.fillEllipse (cx - outerR, cy - outerR, outerR * 2.0f, outerR * 2.0f);

        g.setColour (Theme::line);
        g.drawEllipse (cx - outerR, cy - outerR, outerR * 2.0f, outerR * 2.0f, 1.0f);

        // ── Track arc ──────────────────────────────────────────────────────
        const float trackR = outerR - 5.0f;
        {
            Path track;
            track.addCentredArc (cx, cy, trackR, trackR, 0.0f,
                                 rotaryStartAngle, rotaryEndAngle, true);
            g.setColour (Theme::track);
            g.strokePath (track, PathStrokeType (3.5f,
                                                 PathStrokeType::curved,
                                                 PathStrokeType::rounded));
        }

        // ── Value arc (orange gradient) ────────────────────────────────────
        if (sliderPos > 0.001f)
        {
            Path valueArc;
            valueArc.addCentredArc (cx, cy, trackR, trackR, 0.0f,
                                    rotaryStartAngle, angle, true);
            ColourGradient arcGrad (Theme::accent, cx, cy - trackR,
                                    Theme::accent.darker (0.4f), cx, cy + trackR,
                                    false);
            g.setGradientFill (arcGrad);
            g.strokePath (valueArc, PathStrokeType (3.5f,
                                                    PathStrokeType::curved,
                                                    PathStrokeType::rounded));
        }

        // ── Modulation ring (Serum-style) ──────────────────────────────────
        // Rendered only when the slider carries a real "modDepth" property,
        // set by the owning component from an actual modulation source
        // (см. §1 CLAUDE.md — никаких колец «в никуда»).
        {
            const auto& props = slider.getProperties();
            if (props.contains ("modDepth"))
            {
                const float depth = (float) jlimit (0.0, 1.0, (double) props["modDepth"]);
                if (depth > 0.001f)
                {
                    const juce::Colour modCol = props.contains ("modColour")
                        ? juce::Colour ((juce::uint32) (int) props["modColour"])
                        : Theme::cyan;
                    const float ringR = trackR + 4.0f;               // снаружи value-дуги
                    // диапазон модуляции вокруг текущего значения (Serum-идиома):
                    const float span  = depth * (rotaryEndAngle - rotaryStartAngle);
                    const float a0    = angle;                        // от текущего значения
                    const float a1    = jlimit (rotaryStartAngle, rotaryEndAngle, angle + span);
                    juce::Path ring;
                    ring.addCentredArc (cx, cy, ringR, ringR, 0.0f, a0, a1, true);
                    g.setColour (modCol.withAlpha (0.85f));
                    g.strokePath (ring, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    // точка на конце диапазона
                    const float dotX = cx + ringR * std::sin (a1);
                    const float dotY = cy - ringR * std::cos (a1);
                    const float rdot = 2.2f;
                    g.setColour (modCol);
                    g.fillEllipse (dotX - rdot, dotY - rdot, rdot*2.0f, rdot*2.0f);
                }
            }
        }

        // ── Inner knob body ────────────────────────────────────────────────
        const float knobR = outerR * 0.60f;
        {
            ColourGradient kg (Theme::raised,
                               cx - knobR * 0.4f, cy - knobR * 0.4f,
                               Theme::bg,
                               cx + knobR * 0.4f, cy + knobR * 0.4f,
                               false);
            g.setGradientFill (kg);
            g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
        }

        g.setColour (Theme::line.brighter (0.2f));
        g.drawEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

        // ── Pointer dot ────────────────────────────────────────────────────
        const float dotDist = knobR * 0.68f;
        const float dotR    = jmax (1.5f, knobR * 0.11f);
        const float dotX    = cx + dotDist * std::sin (angle);
        const float dotY    = cy - dotDist * std::cos (angle);

        g.setColour (Theme::accent);
        g.fillEllipse (dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);

        // Subtle glow around pointer dot
        g.setColour (Theme::accent.withAlpha (0.25f));
        g.fillEllipse (dotX - dotR * 2.2f, dotY - dotR * 2.2f,
                       dotR * 4.4f, dotR * 4.4f);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FiltreControlLookAndFeel)
};


//==============================================================================
// ButtonFilterLookAndFeel
// Apply to MidiButton for a modern rounded toggle with glow.
//==============================================================================
class ButtonFilterLookAndFeel : public LookAndFeel_V4
{
public:
    ButtonFilterLookAndFeel() = default;

    void drawButtonBackground (Graphics& g, Button& button,
                               const Colour& /*backgroundColour*/,
                               bool isMouseOverButton,
                               bool isButtonDown) override
    {
        const auto  bounds = button.getLocalBounds().toFloat().reduced (1.0f);
        const float cr     = bounds.getHeight() * 0.32f;
        const bool  isOn   = button.getToggleState();

        if (isOn)
        {
            // Outer glow rings
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (Theme::accent.withAlpha (0.07f * i));
                g.fillRoundedRectangle (bounds.expanded (i * 1.8f), cr + i * 1.8f);
            }

            // Active fill
            ColourGradient grad (Theme::accent.darker (0.2f), bounds.getCentreX(), bounds.getY(),
                                 Theme::accent.darker (0.6f), bounds.getCentreX(), bounds.getBottom(),
                                 false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (bounds, cr);

            // Orange rim
            g.setColour (Theme::accent.withAlpha (0.85f));
            g.drawRoundedRectangle (bounds, cr, 1.0f);
        }
        else
        {
            const Colour base = isButtonDown   ? Theme::raised.brighter (0.1f)
                              : isMouseOverButton ? Theme::raised
                                                  : Theme::panel;
            g.setColour (base);
            g.fillRoundedRectangle (bounds, cr);

            g.setColour (Theme::line);
            g.drawRoundedRectangle (bounds, cr, 1.0f);
        }
    }

    void drawButtonText (Graphics& g, TextButton& button,
                         bool /*isMouseOverButton*/, bool /*isButtonDown*/) override
    {
        const bool isOn = button.getToggleState();
        g.setColour (isOn ? Theme::text : Theme::dim);
        g.setFont (Font (button.getHeight() * 0.40f, Font::bold));
        g.drawFittedText (button.getButtonText(),
                          button.getLocalBounds().reduced (4, 0),
                          Justification::centred, 1);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonFilterLookAndFeel)
};


//==============================================================================
// SwitchFilter
//
// Three-state segmented control: LP | BP | HP
// Drop-in replacement for MidiRadio — exposes the same getValueObject() API.
//
// Value mapping:  0 = LP   1 = BP   2 = HP
//==============================================================================
class SwitchFilter : public Component, private Value::Listener
{
public:
    SwitchFilter()
    {
        stateValue.addListener (this);
        stateValue.setValue (0);
    }

    ~SwitchFilter() override
    {
        stateValue.removeListener (this);
    }

    //──────────────────────────────────────────────────────────────────────────
    // MidiRadio-compatible interface
    //──────────────────────────────────────────────────────────────────────────

    /** Returns a reference to the internal Value so it can be bound via referTo(). */
    Value& getValueObject()  { return stateValue; }

    int  getValue()  const   { return (int) stateValue.getValue(); }
    void setValue (int v)    { stateValue.setValue (jlimit (0, 2, v)); }

    /** No-op — kept for drop-in compatibility with addRadio() call sites. */
    void addRadio (const String& /*label*/, int /*radioGroupId*/) {}

    //──────────────────────────────────────────────────────────────────────────
    // Component
    //──────────────────────────────────────────────────────────────────────────

    void paint (Graphics& g) override
    {
        const auto  bounds = getLocalBounds().toFloat();
        const float h      = bounds.getHeight();
        const float segW   = bounds.getWidth() / 3.0f;
        const float cr     = h * 0.28f;
        const int   active = getValue();

        // Background pill
        g.setColour (Theme::bg);
        g.fillRoundedRectangle (bounds, cr);

        // Active segment
        {
            const Rectangle<float> seg (bounds.getX() + active * segW,
                                        bounds.getY(), segW, h);

            // Glow halo behind segment
            g.setColour (Theme::accent.withAlpha (0.15f));
            g.fillRoundedRectangle (seg.expanded (3.0f), cr + 3.0f);

            // Clip to pill so corners stay clean
            g.saveState();
            Path pill;
            pill.addRoundedRectangle (bounds, cr);
            g.reduceClipRegion (pill);

            ColourGradient fg (Theme::accent, seg.getCentreX(), seg.getY(),
                               Theme::accent.darker (0.4f), seg.getCentreX(), seg.getBottom(),
                               false);
            g.setGradientFill (fg);
            g.fillRect (seg.reduced (2.0f, 2.0f));

            g.restoreState();
        }

        // Labels + dividers
        const StringArray labels { "LP", "BP", "HP" };
        const Font  font (h * 0.50f, Font::bold);

        for (int i = 0; i < 3; ++i)
        {
            const Rectangle<float> seg (bounds.getX() + i * segW,
                                        bounds.getY(), segW, h);

            g.setFont (font);
            g.setColour (i == active ? Theme::text : Theme::dim);
            g.drawText (labels[i], seg.toNearestInt(), Justification::centred, false);

            // Divider between segments
            if (i < 2)
            {
                g.setColour (Theme::line);
                g.drawLine (bounds.getX() + (i + 1) * segW,
                            bounds.getY() + h * 0.18f,
                            bounds.getX() + (i + 1) * segW,
                            bounds.getY() + h * 0.82f,
                            1.0f);
            }
        }

        // Outer border
        g.setColour (Theme::line);
        g.drawRoundedRectangle (bounds.reduced (0.5f), cr, 1.0f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        const int newState = jlimit (0, 2,
                                     (int) ((float) e.x / ((float) getWidth() / 3.0f)));
        stateValue.setValue (newState);
        repaint();
    }

    void resized() override {}

private:
    void valueChanged (Value&) override { repaint(); }

    Value stateValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwitchFilter)
};
