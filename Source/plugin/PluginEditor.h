#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace ur
{
class UprightRollContent;

// The string from nut to bridge, swinging with the output level, with a marker where the
// finger plucks it and lamps for which finger played the last note.
class StringView : public juce::Component, public juce::SettableTooltipClient
{
public:
    StringView (UprightRollProcessor&, UprightRollContent&);
    void paint (juce::Graphics&) override;
    void tick();

private:
    UprightRollProcessor& proc;
    UprightRollContent& owner;
    std::array<float, 1024> buf {};
    float level = 0, phase = 0;
};

// Output waveform, stabilised on a rising zero crossing.
class Scope : public juce::Component
{
public:
    Scope (UprightRollProcessor& p, UprightRollContent& o) : proc (p), owner (o) {}
    void paint (juce::Graphics&) override;
private:
    UprightRollProcessor& proc;
    UprightRollContent& owner;
    std::array<float, 2048> buf {};
};

class UprightRollContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1000, H = 664;

    explicit UprightRollContent (UprightRollProcessor&);
    ~UprightRollContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    const Theme& theme() const { return lnf.theme(); }
    void refreshNow() { timerCallback(); }
    std::function<void (float)> onScaleChange;

private:
    struct Knob
    {
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Panel { juce::String title; juce::Rectangle<int> bounds; };

    Knob& addKnob (const juce::String& label, const char* paramId, const juce::String& tip);
    void placeKnobs (const std::vector<Knob*>&, juce::Rectangle<int> area);
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;
    Knob* knob (const juce::String& label);

    UprightRollProcessor& proc;
    RollLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;
    StringView stringView;
    Scope scope;
    juce::MidiKeyboardComponent keyboard;

    juce::ComboBox themeBox, scaleBox;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    juce::Label noteLabel;

    juce::Image background;
    juce::String shownPreset;
    int shownFinger = -1;
    bool shownGate = false, shownGhost = false;
    juce::Rectangle<int> lampArea;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UprightRollContent)
};

class UprightRollEditor : public juce::AudioProcessorEditor
{
public:
    explicit UprightRollEditor (UprightRollProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    UprightRollContent& getContent() { return content; }
    void setScale (float s);

private:
    UprightRollProcessor& proc;
    UprightRollContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UprightRollEditor)
};
} // namespace ur
