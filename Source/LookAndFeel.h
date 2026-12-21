#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace meridia
{

namespace Colours
{
    inline const juce::Colour bg          { 0xff0e1013 };
    inline const juce::Colour card        { 0xff16191d };
    inline const juce::Colour inset       { 0xff1c2026 };
    inline const juce::Colour border      { 0xff252a30 };
    inline const juce::Colour gridLine    { 0xff22262c };
    inline const juce::Colour amber       { 0xfff5a623 };
    inline const juce::Colour mint        { 0xff38d39f };
    inline const juce::Colour coral       { 0xffd98468 };
    inline const juce::Colour cream       { 0xffeae7dc };
    inline const juce::Colour darkInk     { 0xff141619 };
    inline const juce::Colour textMuted   { 0xff8d939c };
    inline const juce::Colour textFaint   { 0xff626770 };
    inline const juce::Colour danger      { 0xffe85d5d };
    inline const juce::Colour tickOff     { 0xff353941 };
}

enum class IconType
{
    Undo = 0,
    Redo,
    Expand,
    Collapse,
    FileIO,
    Match,
    Help,
    ChevronLeft,
    ChevronRight
};

juce::Colour getBandColour (int bandIndex) noexcept;

// Subtle multi-layer floating card shadow for High-DPI Kronoson expanded mode.
void drawFloatingCard (juce::Graphics& g, juce::Rectangle<float> bounds,
                       float radius = 10.0f, bool withShadow = false);

// Crisp vector path icons (DPI-independent, no external bitmaps or font glyphs).
void drawVectorIcon (juce::Graphics& g, IconType icon, juce::Rectangle<float> bounds,
                     juce::Colour colour, float strokeWidth = 1.6f);

class MeridiaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MeridiaLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool isHighlighted, bool isDown) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

// Pill toggle switch with warm amber or mint active state.
class PillSwitch : public juce::ToggleButton
{
public:
    explicit PillSwitch (const juce::String& text = {}, juce::Colour activeTint = Colours::amber);
    void paintButton (juce::Graphics& g, bool isHighlighted, bool) override;

private:
    juce::Colour activeColor;
};

// Circular power/bypass button matching the top-right glowing amber indicator.
class BypassPowerButton : public juce::ToggleButton
{
public:
    BypassPowerButton();
    void paintButton (juce::Graphics& g, bool isHighlighted, bool) override;
};

// Crisp High-DPI icon button used in Top Bar (Undo, Redo, Expand/Collapse, Menu, Help).
class VectorIconButton : public juce::Button
{
public:
    explicit VectorIconButton (IconType initialIcon, const juce::String& name = {});
    void setIcon (IconType newIcon);
    void setActiveTint (juce::Colour tint);
    void paintButton (juce::Graphics& g, bool isHighlighted, bool isDown) override;

private:
    IconType icon;
    juce::Colour activeTint { Colours::amber };
};

} // namespace meridia
