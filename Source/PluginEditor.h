#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// ============================================================================
//  Look & Feel brasa (carbón + naranja ardiente)
// ============================================================================
class DrumaticsLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DrumaticsLookAndFeel();
    juce::Colour accent { 0xffff6a1f };

    static juce::Font mono (float h, bool bold = false);

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getPopupMenuFont() override { return mono (14.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcut, const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
};

// ============================================================================
//  Slider de afinación: arrastrar = semitonos enteros, Ctrl/Cmd + arrastrar = fino (cents)
// ============================================================================
class SnapSlider : public juce::Slider
{
public:
    bool semitoneSnap = false;
    double snapValue (double attempted, DragMode mode) override
    {
        if (semitoneSnap && mode != notDragging && ! juce::ModifierKeys::currentModifiers.isCommandDown()
            && ! juce::ModifierKeys::currentModifiers.isCtrlDown() && ! juce::ModifierKeys::currentModifiers.isAltDown())
            return std::round (attempted);
        return attempted;
    }
};

// ============================================================================
//  Perilla con etiqueta
// ============================================================================
class EmberKnob : public juce::Component
{
public:
    EmberKnob (juce::AudioProcessorValueTreeState& s, const juce::String& paramId,
               const juce::String& label, const juce::String& hint, const juce::String& tooltip, bool big);
    void resized() override;
    void paint (juce::Graphics&) override;
    void rebind (const juce::String& paramId);

    SnapSlider slider;
private:
    juce::AudioProcessorValueTreeState& state;
    juce::String label, hint;
    bool big;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ============================================================================
//  Rejilla de 12 pads con ondas de choque
// ============================================================================
class PadGrid : public juce::Component
{
public:
    explicit PadGrid (DrumaticsAudioProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick (double now);
    void refreshTooltips();
    std::function<void (int)> onSelect;
    int selected = 2;
    juce::Colour accent { 0xffff6a1f };
private:
    juce::Rectangle<float> padRect (int i) const;
    DrumaticsAudioProcessor& proc;
    std::array<SnapSlider, drumatics::kNumPads> tuneKnobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, drumatics::kNumPads> tuneAttach;
    std::array<uint32_t, drumatics::kNumPads> seen {};
    std::array<double, drumatics::kNumPads> hitTime {};
    std::array<float, drumatics::kNumPads> hitVel {};
    double now = 0.0;
    int tipStyle = -1;
};

// ============================================================================
//  Sismógrafo: papel que avanza con la salida y marca cada golpe
// ============================================================================
class SeismoView : public juce::Component
{
public:
    explicit SeismoView (DrumaticsAudioProcessor& p) : proc (p) { setOpaque (true); }
    void paint (juce::Graphics&) override;
    void tick (double now);
    juce::Colour accent { 0xffff6a1f };
private:
    DrumaticsAudioProcessor& proc;
    std::array<float, 1024> data {};
    std::array<uint32_t, drumatics::kNumPads> seen {};
    struct Mark { int pad; double t; float vel; };
    std::vector<Mark> marks;
    double now = 0.0;
};

// ============================================================================
//  Tira de pasos del OSTINATO
// ============================================================================
class StepStrip : public juce::Component
{
public:
    explicit StepStrip (DrumaticsAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    juce::Colour accent { 0xffff6a1f };
private:
    DrumaticsAudioProcessor& proc;
};

// ============================================================================
//  Editor
// ============================================================================
class DrumaticsAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DrumaticsAudioProcessorEditor (DrumaticsAudioProcessor&);
    ~DrumaticsAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPresetMenu();
    void showPatternMenu();
    void stepPreset (int delta);
    void selectPad (int pad);

    DrumaticsAudioProcessor& proc;
    DrumaticsLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    juce::OwnedArray<juce::TextButton> styleButtons;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, mutateButton { "MUTATE" };
    juce::TextButton patternButton, playButton { "PLAY" };

    PadGrid pads;
    SeismoView seismo;
    StepStrip steps;

    std::unique_ptr<EmberKnob> kSize, kPower, kEnsemble, kDistance, kTension, kTone;
    std::unique_ptr<EmberKnob> kGrit, kSub, kTail, kWidth;
    std::unique_ptr<EmberKnob> kHall, kGlue, kVolume, kIntensity;
    std::unique_ptr<EmberKnob> kPadTune, kPadDecay, kPadLevel, kPadPan;

    juce::Rectangle<int> rHeader, rStyles, rPads, rSeismo, rOst, rCore, rPadEdit, rChar, rFx, rMaster, meterArea;
    int shownStyle = -1;
    float meter = 0.0f;
    double clock = 0.0;
    juce::Image logo, logoGlow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumaticsAudioProcessorEditor)
};
