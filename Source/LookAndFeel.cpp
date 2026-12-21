#include "LookAndFeel.h"
#include <array>
#include <cmath>

namespace meridia
{

juce::Colour getBandColour (int bandIndex) noexcept
{
    static const std::array<juce::Colour, 8> palette = {
        Colours::amber,               // Band 1
        Colours::cream,               // Band 2
        Colours::mint,                // Band 3
        Colours::coral,               // Band 4
        juce::Colour (0xff7da7d9),    // Band 5
        juce::Colour (0xffc49bd6),    // Band 6
        juce::Colour (0xffd9c26b),    // Band 7
        juce::Colour (0xff7ec6c6)     // Band 8
    };
    return palette[static_cast<size_t> (juce::jlimit (0, 7, bandIndex))];
}

void drawFloatingCard (juce::Graphics& g, juce::Rectangle<float> bounds,
                       float radius, bool withShadow)
{
    if (withShadow)
    {
        for (int s = 3; s >= 1; --s)
        {
            const float spread = static_cast<float> (s) * 2.5f;
            const auto sr = bounds.expanded (spread, spread * 0.6f).translated (0.0f, static_cast<float> (s) * 1.4f);
            g.setColour (juce::Colours::black.withAlpha (0.14f / static_cast<float> (s)));
            g.fillRoundedRectangle (sr, radius + spread * 0.5f);
        }
    }

    g.setColour (Colours::card);
    g.fillRoundedRectangle (bounds, radius);
    g.setColour (Colours::border);
    g.drawRoundedRectangle (bounds.reduced (0.5f), radius, 1.0f);
}

void drawVectorIcon (juce::Graphics& g, IconType icon, juce::Rectangle<float> bounds,
                     juce::Colour colour, float strokeWidth)
{
    const auto r = bounds.reduced (1.5f);
    const float cx = r.getCentreX();
    const float cy = r.getCentreY();
    const float hw = r.getWidth() * 0.42f;
    const float hh = r.getHeight() * 0.42f;

    juce::Path p;
    switch (icon)
    {
        case IconType::Undo:
            p.startNewSubPath (cx + hw, cy + hh * 0.55f);
            p.cubicTo (cx + hw, cy - hh * 0.45f, cx - hw * 0.2f, cy - hh * 0.45f, cx - hw * 0.72f, cy - hh * 0.2f);
            p.startNewSubPath (cx - hw * 0.35f, cy - hh * 0.78f);
            p.lineTo (cx - hw * 0.85f, cy - hh * 0.16f);
            p.lineTo (cx - hw * 0.18f, cy + hh * 0.18f);
            break;

        case IconType::Redo:
            p.startNewSubPath (cx - hw, cy + hh * 0.55f);
            p.cubicTo (cx - hw, cy - hh * 0.45f, cx + hw * 0.2f, cy - hh * 0.45f, cx + hw * 0.72f, cy - hh * 0.2f);
            p.startNewSubPath (cx + hw * 0.35f, cy - hh * 0.78f);
            p.lineTo (cx + hw * 0.85f, cy - hh * 0.16f);
            p.lineTo (cx + hw * 0.18f, cy + hh * 0.18f);
            break;

        case IconType::Expand:
            // Top-right corner
            p.startNewSubPath (cx + hw * 0.15f, cy - hh);
            p.lineTo (cx + hw, cy - hh);
            p.lineTo (cx + hw, cy - hh * 0.15f);
            p.startNewSubPath (cx + hw, cy - hh);
            p.lineTo (cx + hw * 0.25f, cy - hh * 0.25f);
            // Bottom-left corner
            p.startNewSubPath (cx - hw * 0.15f, cy + hh);
            p.lineTo (cx - hw, cy + hh);
            p.lineTo (cx - hw, cy + hh * 0.15f);
            p.startNewSubPath (cx - hw, cy + hh);
            p.lineTo (cx - hw * 0.25f, cy + hh * 0.25f);
            break;

        case IconType::Collapse:
            p.startNewSubPath (cx + hw * 0.18f, cy - hh * 0.82f);
            p.lineTo (cx + hw * 0.18f, cy - hh * 0.18f);
            p.lineTo (cx + hw * 0.82f, cy - hh * 0.18f);
            p.startNewSubPath (cx + hw * 0.18f, cy - hh * 0.18f);
            p.lineTo (cx + hw, cy - hh);

            p.startNewSubPath (cx - hw * 0.18f, cy + hh * 0.82f);
            p.lineTo (cx - hw * 0.18f, cy + hh * 0.18f);
            p.lineTo (cx - hw * 0.82f, cy + hh * 0.18f);
            p.startNewSubPath (cx - hw * 0.18f, cy + hh * 0.18f);
            p.lineTo (cx - hw, cy + hh);
            break;

        case IconType::FileIO:
            p.addRoundedRectangle (cx - hw * 0.9f, cy - hh * 0.72f, hw * 1.8f, hh * 1.44f, 1.5f);
            p.startNewSubPath (cx - hw * 0.9f, cy - hh * 0.30f);
            p.lineTo (cx - hw * 0.15f, cy - hh * 0.30f);
            p.lineTo (cx + hw * 0.05f, cy - hh * 0.72f);
            break;

        case IconType::Match:
            p.startNewSubPath (cx - hw, cy + hh * 0.25f);
            p.cubicTo (cx - hw * 0.45f, cy - hh * 0.95f, cx + hw * 0.1f, cy + hh * 0.95f, cx + hw, cy - hh * 0.25f);
            p.startNewSubPath (cx - hw, cy - hh * 0.15f);
            p.lineTo (cx + hw, cy - hh * 0.15f);
            break;

        case IconType::Help:
            p.startNewSubPath (cx - hw * 0.45f, cy - hh * 0.42f);
            p.cubicTo (cx - hw * 0.45f, cy - hh, cx + hw * 0.55f, cy - hh, cx + hw * 0.55f, cy - hh * 0.32f);
            p.cubicTo (cx + hw * 0.55f, cy + hh * 0.08f, cx, cy + hh * 0.08f, cx, cy + hh * 0.35f);
            g.setColour (colour);
            g.fillEllipse (cx - 1.15f, cy + hh * 0.65f, 2.3f, 2.3f);
            break;

        case IconType::ChevronLeft:
            p.startNewSubPath (cx + hw * 0.25f, cy - hh * 0.65f);
            p.lineTo (cx - hw * 0.35f, cy);
            p.lineTo (cx + hw * 0.25f, cy + hh * 0.65f);
            break;

        case IconType::ChevronRight:
            p.startNewSubPath (cx - hw * 0.25f, cy - hh * 0.65f);
            p.lineTo (cx + hw * 0.35f, cy);
            p.lineTo (cx - hw * 0.25f, cy + hh * 0.65f);
            break;
    }

    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

MeridiaLookAndFeel::MeridiaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, Colours::bg);
    setColour (juce::PopupMenu::backgroundColourId, Colours::card);
    setColour (juce::PopupMenu::textColourId, Colours::cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::amber.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, Colours::cream);
    setColour (juce::ComboBox::backgroundColourId, Colours::inset);
    setColour (juce::ComboBox::outlineColourId, Colours::border);
    setColour (juce::ComboBox::textColourId, Colours::cream);
    setColour (juce::ComboBox::arrowColourId, Colours::textMuted);
    setColour (juce::TextButton::buttonColourId, Colours::inset);
    setColour (juce::TextButton::buttonOnColourId, Colours::cream);
    setColour (juce::TextButton::textColourOffId, Colours::cream);
    setColour (juce::TextButton::textColourOnId, Colours::darkInk);
    setColour (juce::TooltipWindow::backgroundColourId, Colours::card);
    setColour (juce::TooltipWindow::textColourId, Colours::cream);
    setColour (juce::TooltipWindow::outlineColourId, Colours::border);
}

void MeridiaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (
        static_cast<float> (x), static_cast<float> (y),
        static_cast<float> (width), static_cast<float> (height)).reduced (2.0f);

    const float maxR = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float tickOuter = maxR - 1.0f;
    const float tickInner = tickOuter - juce::jlimit (3.0f, 4.5f, maxR * 0.13f);
    const float knobR = tickInner - 3.0f;

    const bool isBipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    const int numTicks = 33;

    for (int i = 0; i < numTicks; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float ang = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin (ang);
        const float cosA = -std::cos (ang);

        bool lit = false;
        if (isBipolar)
        {
            const float lo = juce::jmin (0.5f, sliderPos);
            const float hi = juce::jmax (0.5f, sliderPos);
            lit = (norm >= lo - 0.005f && norm <= hi + 0.005f);
        }
        else
        {
            lit = (norm <= sliderPos + 0.005f);
        }

        g.setColour (lit ? Colours::cream.withAlpha (0.92f) : Colours::tickOff);
        g.drawLine (cx + sinA * tickInner, cy + cosA * tickInner,
                    cx + sinA * tickOuter, cy + cosA * tickOuter,
                    lit ? 1.25f : 0.95f);
    }

    juce::ColourGradient bezelGrad (juce::Colour (0xffa8adb4), cx, cy - knobR,
                                    juce::Colour (0xff3c3f45), cx, cy + knobR, false);
    g.setGradientFill (bezelGrad);
    g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

    const float capR = knobR - 2.8f;
    juce::ColourGradient capGrad (juce::Colour (0xff2e3137), cx, cy - capR,
                                  juce::Colour (0xff1a1d21), cx, cy + capR, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float sinV = std::sin (angle);
    const float cosV = -std::cos (angle);
    g.setColour (Colours::cream);
    g.drawLine (cx + sinV * (capR * 0.25f), cy + cosV * (capR * 0.25f),
                cx + sinV * (capR * 0.90f), cy + cosV * (capR * 0.90f), 1.9f);
}

void MeridiaLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float, float,
                                           juce::Slider::SliderStyle style, juce::Slider&)
{
    if (style != juce::Slider::LinearHorizontal)
        return;

    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float trackX = static_cast<float> (x) + 4.0f;
    const float trackW = static_cast<float> (width) - 8.0f;
    const float trackH = 3.0f;

    g.setColour (Colours::border);
    g.fillRoundedRectangle (trackX, cy - trackH * 0.5f, trackW, trackH, 1.5f);

    const float fillW = juce::jlimit (0.0f, trackW, sliderPos - trackX);
    g.setColour (Colours::amber);
    g.fillRoundedRectangle (trackX, cy - trackH * 0.5f, fillW, trackH, 1.5f);

    const float thumbR = 5.5f;
    const float tx = juce::jlimit (trackX, trackX + trackW, sliderPos);
    g.setColour (Colours::cream);
    g.fillEllipse (tx - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawEllipse (tx - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f, 1.0f);
}

void MeridiaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool isHighlighted, bool isDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = backgroundColour;

    if (! button.getToggleState())
    {
        if (isDown)             fill = fill.brighter (0.14f);
        else if (isHighlighted) fill = fill.brighter (0.07f);
    }

    g.setColour (button.isEnabled() ? fill : fill.withAlpha (0.45f));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (button.getToggleState() ? Colours::cream
                : isHighlighted          ? Colours::border.brighter (0.35f)
                                         : Colours::border);
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);
}

void MeridiaLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (
        0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

    // Crisp vector downward chevron on the right edge
    const float ax = static_cast<float> (width) - 12.0f;
    const float ay = static_cast<float> (height) * 0.5f;
    juce::Path chev;
    chev.startNewSubPath (ax - 3.5f, ay - 1.6f);
    chev.lineTo (ax, ay + 2.0f);
    chev.lineTo (ax + 3.5f, ay - 1.6f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void MeridiaLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, juce::jmax (1, box.getWidth() - 26), box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

juce::Font MeridiaLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (11.0f, juce::Font::bold));
}

juce::Font MeridiaLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (11.0f));
}

PillSwitch::PillSwitch (const juce::String& text, juce::Colour activeTint)
    : juce::ToggleButton (text), activeColor (activeTint)
{
    setClickingTogglesState (true);
}

void PillSwitch::paintButton (juce::Graphics& g, bool isHighlighted, bool)
{
    const auto bounds = getLocalBounds().toFloat();
    const float pillH = 18.0f;
    const float pillW = 34.0f;
    const float pillY = bounds.getCentreY() - pillH * 0.5f;
    const juce::Rectangle<float> pill (bounds.getX() + 1.0f, pillY, pillW, pillH);

    const bool on = getToggleState();
    auto track = on ? activeColor : Colours::inset;
    if (isHighlighted)
        track = track.brighter (0.08f);

    g.setColour (track);
    g.fillRoundedRectangle (pill, pillH * 0.5f);
    g.setColour (on ? activeColor.brighter (0.15f) : Colours::border);
    g.drawRoundedRectangle (pill, pillH * 0.5f, 1.0f);

    const float thumbD = 12.0f;
    const float thumbX = on ? (pill.getRight() - thumbD - 3.0f) : (pill.getX() + 3.0f);
    g.setColour (on ? Colours::darkInk : Colours::textMuted);
    g.fillEllipse (thumbX, pill.getCentreY() - thumbD * 0.5f, thumbD, thumbD);

    if (getButtonText().isNotEmpty())
    {
        g.setColour (on ? Colours::cream : Colours::textMuted);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (getButtonText(),
                    bounds.withTrimmedLeft (pillW + 8.0f),
                    juce::Justification::centredLeft);
    }
}

BypassPowerButton::BypassPowerButton()
{
    setClickingTogglesState (true);
    setTooltip ("Bypass global del plugin");
}

void BypassPowerButton::paintButton (juce::Graphics& g, bool isHighlighted, bool)
{
    const auto bounds = getLocalBounds().toFloat().reduced (1.5f);
    const bool bypassed = getToggleState();
    const bool active = ! bypassed;

    if (active)
    {
        g.setColour (Colours::amber.withAlpha (0.20f));
        g.fillEllipse (bounds.expanded (2.5f));
    }

    g.setColour (Colours::inset.brighter (isHighlighted ? 0.08f : 0.0f));
    g.fillEllipse (bounds);
    g.setColour (active ? Colours::amber.withAlpha (0.80f) : Colours::border);
    g.drawEllipse (bounds, 1.2f);

    const float dotR = 5.0f;
    g.setColour (active ? Colours::amber : Colours::textFaint);
    g.fillEllipse (bounds.getCentreX() - dotR, bounds.getCentreY() - dotR, dotR * 2.0f, dotR * 2.0f);
}

VectorIconButton::VectorIconButton (IconType initialIcon, const juce::String& name)
    : juce::Button (name), icon (initialIcon)
{
}

void VectorIconButton::setIcon (IconType newIcon)
{
    if (icon != newIcon)
    {
        icon = newIcon;
        repaint();
    }
}

void VectorIconButton::setActiveTint (juce::Colour tint)
{
    activeTint = tint;
    repaint();
}

void VectorIconButton::paintButton (juce::Graphics& g, bool isHighlighted, bool isDown)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();

    juce::Colour bg = on ? activeTint.withAlpha (0.18f) : Colours::inset;
    if (isDown)             bg = bg.brighter (0.14f);
    else if (isHighlighted) bg = bg.brighter (0.07f);

    g.setColour (isEnabled() ? bg : bg.withAlpha (0.4f));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (on ? activeTint : (isHighlighted ? Colours::border.brighter (0.35f) : Colours::border));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

    const auto iconCol = ! isEnabled() ? Colours::textFaint.withAlpha (0.5f)
                       : on            ? activeTint
                       : isHighlighted ? Colours::cream
                                       : Colours::textMuted;
    drawVectorIcon (g, icon, bounds.reduced (5.0f), iconCol, 1.55f);
}

} // namespace meridia
