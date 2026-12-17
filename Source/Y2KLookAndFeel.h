#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace y2k
{
namespace colours
{
    inline const juce::Colour silverHi    { 0xffe9edf2 };
    inline const juce::Colour silverMid   { 0xffc3c9d2 };
    inline const juce::Colour silverLo    { 0xff8f97a3 };
    inline const juce::Colour graphite    { 0xff2a2f38 };
    inline const juce::Colour ink         { 0xff1b2433 };
    inline const juce::Colour cyber       { 0xff12b8ff };
    inline const juce::Colour cyberBright { 0xff6ff0ff };
    inline const juce::Colour lcdDark     { 0xff04111f };
    inline const juce::Colour lcdMid      { 0xff0a2748 };
}

inline juce::Font uiFont (float height, int style = juce::Font::bold)
{
    return juce::Font (juce::FontOptions (height, style));
}

inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
{
    juce::ColourGradient grad (colours::silverHi, c.x - r * 0.4f, c.y - r * 0.5f,
                               colours::silverLo.darker (0.4f), c.x + r * 0.6f, c.y + r * 0.7f, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
    g.setColour (colours::graphite.withAlpha (0.7f));
    g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.0f);
    g.setColour (colours::graphite.withAlpha (0.85f));
    g.drawLine (c.x - r * 0.6f, c.y + r * 0.35f, c.x + r * 0.6f, c.y - r * 0.35f, 1.4f);
}

class Y2KLookAndFeel : public juce::LookAndFeel_V4
{
public:
    Y2KLookAndFeel()
    {
        using namespace colours;
        setColour (juce::Slider::textBoxTextColourId,        ink);
        setColour (juce::Slider::textBoxOutlineColourId,     juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId,  juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId,   cyber.withAlpha (0.4f));
        setColour (juce::Label::textColourId,                ink);
        setColour (juce::ComboBox::textColourId,             cyberBright);
        setColour (juce::ComboBox::arrowColourId,            cyberBright);
        setColour (juce::PopupMenu::backgroundColourId,      lcdDark);
        setColour (juce::PopupMenu::textColourId,            cyberBright);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, cyber);
        setColour (juce::PopupMenu::highlightedTextColourId, lcdDark);
        setColour (juce::TextButton::textColourOffId,        ink);
        setColour (juce::TextButton::textColourOnId,         ink);
        setColour (juce::ToggleButton::textColourId,         ink);
    }

    //==========================================================================
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        using namespace colours;
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        const float d = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto c = bounds.getCentre();
        const float r = d * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);

        // scale track + value arc
        const float arcR = r - 1.5f;
        juce::Path track, value;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (graphite.withAlpha (0.55f));
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (cyber.withAlpha (0.35f));
        g.strokePath (value, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (cyber);
        g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // knob body: soft shadow, chrome cap, bevel
        const float bodyR = r - 7.0f;
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.fillEllipse (c.x - bodyR + 1.5f, c.y - bodyR + 3.0f, bodyR * 2.0f, bodyR * 2.0f);

        juce::ColourGradient body (silverHi, c.x - bodyR * 0.6f, c.y - bodyR * 0.8f,
                                   graphite.brighter (0.15f), c.x + bodyR * 0.7f, c.y + bodyR * 0.9f, false);
        body.addColour (0.45, silverMid);
        body.addColour (0.55, silverLo);
        g.setGradientFill (body);
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        g.setColour (graphite.withAlpha (0.75f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

        const float capR = bodyR * 0.62f;
        juce::ColourGradient cap (graphite.brighter (0.25f), c.x, c.y - capR, graphite.darker (0.3f), c.x, c.y + capR, false);
        g.setGradientFill (cap);
        g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);

        // pointer
        juce::Path p;
        const float len = bodyR * 0.95f;
        p.addRoundedRectangle (-1.6f, -len, 3.2f, len * 0.55f, 1.4f);
        g.setColour (cyberBright);
        g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    //==========================================================================
    void drawComboBox (juce::Graphics& g, int width, int height, bool isDown,
                       int, int, int, int, juce::ComboBox& box) override
    {
        using namespace colours;
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);

        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 5.0f);     // bevel highlight under the well

        g.setGradientFill (juce::ColourGradient::vertical (lcdDark, r.getY(), lcdMid, r.getBottom()));
        g.fillRoundedRectangle (r, 5.0f);

        g.setColour (isDown || box.hasKeyboardFocus (false) ? cyberBright : cyber.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 5.0f, 1.3f);

        juce::Path arrow;
        const float ax = (float) width - 14.0f, ay = (float) height * 0.5f;
        arrow.addTriangle (ax - 4.5f, ay - 2.5f, ax + 4.5f, ay - 2.5f, ax, ay + 3.5f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (8, 1, box.getWidth() - 28, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override  { return uiFont (13.0f); }
    juce::Font getPopupMenuFont() override                 { return uiFont (13.0f); }
    juce::Font getLabelFont (juce::Label&) override        { return uiFont (12.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return uiFont (13.0f); }

    //==========================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        using namespace colours;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float corner = 5.0f;

        auto top = silverHi, bottom = silverLo;
        if (down)             std::swap (top, bottom);
        else if (highlighted) { top = top.brighter (0.15f); bottom = bottom.brighter (0.15f); }

        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f), corner);
        g.setGradientFill (juce::ColourGradient::vertical (top, r.getY(), bottom, r.getBottom()));
        g.fillRoundedRectangle (r, corner);
        g.setColour (graphite.withAlpha (0.8f));
        g.drawRoundedRectangle (r, corner, 1.1f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawLine (r.getX() + corner, r.getY() + 1.5f, r.getRight() - corner, r.getY() + 1.5f, 1.0f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        using namespace colours;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);

        g.setGradientFill (juce::ColourGradient::vertical (silverHi, r.getY(), silverLo, r.getBottom()));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (graphite.withAlpha (highlighted ? 1.0f : 0.8f));
        g.drawRoundedRectangle (r, 5.0f, 1.1f);

        // LED
        const auto led = juce::Rectangle<float> (r.getX() + 9.0f, r.getCentreY() - 5.0f, 10.0f, 10.0f);
        if (b.getToggleState())
        {
            g.setColour (cyber.withAlpha (0.35f));
            g.fillEllipse (led.expanded (4.0f));
            g.setColour (cyberBright);
        }
        else
            g.setColour (graphite.withAlpha (0.8f));
        g.fillEllipse (led);
        g.setColour (graphite);
        g.drawEllipse (led, 1.0f);

        g.setColour (ink);
        g.setFont (uiFont (12.0f));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (26.0f), juce::Justification::centredLeft, false);
    }
};
} // namespace y2k
