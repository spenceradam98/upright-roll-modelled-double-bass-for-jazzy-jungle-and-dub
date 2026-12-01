// UI themes. Each one changes the backdrop texture and the knob drawing, not only the colours.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace ur
{
struct Theme
{
    juce::String name;
    juce::Colour bgTop, bgBottom, panel, panelEdge, text, textDim, accent, accent2, knobFace, knobRim, track;
    juce::Colour scopeBg, scope, stepOff, stepOn;
    int knobStyle = 0;   // 0 brass dome, 1 flat cap, 2 chrome knurl, 3 chicken-head
    int texture = 0;     // 1 club haze, 2 speaker grille, 3 brushed metal, 4 wood grain
    float corner = 6.0f;
};

const std::vector<Theme>& themes();

class RollLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RollLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip, const juce::Rectangle<float>& body) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;

    void paintBackdrop (juce::Graphics&, int w, int h) const;

private:
    Theme t;
};
} // namespace ur
