#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include "EQCanvas.h"
#include <array>
#include <functional>
#include <memory>

// 22-segment discrete LED IN/OUT meter card.
// Supports classic wide mode (196 px) and slim floating sidebar mode (78 px) in Expanded view.
class LevelMeterCard : public juce::Component,
                       public juce::SettableTooltipClient,
                       private juce::Timer
{
public:
    explicit LevelMeterCard (MeridiaAudioProcessor& p);
    void setCompactMode (bool compact, bool withShadow) noexcept;
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    static void drawLadder (juce::Graphics& g, juce::Rectangle<float> r, float db, bool& clipFlag);

    MeridiaAudioProcessor& processor;
    float inDb = -60.0f;
    float outDb = -60.0f;
    bool inClip = false;
    bool outClip = false;
    bool compactMode = false;
    bool cardShadow = false;
};

// Reusable knurled metallic knob with double-click-editable value readout.
struct EditableKnob
{
    juce::Slider slider;
    juce::Label nameLabel;
    juce::Label valueLabel;
    std::function<juce::String (float)> formatter;
};

// Dismissible first-run onboarding strip with keyboard shortcut summary.
class OnboardingBanner : public juce::Component
{
public:
    OnboardingBanner();
    std::function<void()> onDismiss;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    juce::TextButton closeBtn { "Entendido" };
};

class MeridiaAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::AudioProcessorValueTreeState::Listener,
                                    private juce::Timer
{
public:
    explicit MeridiaAudioProcessorEditor (MeridiaAudioProcessor&);
    ~MeridiaAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    bool keyPressed (const juce::KeyPress& key) override;
    bool keyStateChanged (bool isKeyDown) override;

private:
    enum class BottomTab { Band = 0, Dynamics, Routing };

    void timerCallback() override;
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void selectBand (int index);
    void switchTab (BottomTab tab);
    void rebindBandAttachments();
    void updateABButtons();
    void updateUndoRedoButtons();
    void updateFilterTypeButtons();
    void updateChannelButtons();
    void updateSlopeCombo();
    void refreshReadouts();
    void toggleExpandedMode();
    void applyExpandedState (bool expand, bool updateParam);
    void showPresetMenu();
    void showFileMenu();
    void showMatchMenu();
    void showSaveUserPresetDialog();
    void nudgeSelectedBand (float freqFactor, float gainDeltaDb, float qFactor);
    void setupKnob (EditableKnob& k, const juce::String& name, std::function<juce::String (float)> fmt, const juce::String& tip);
    void attachEditableValue (EditableKnob& k, const juce::String& paramId);

    MeridiaAudioProcessor& audioProcessor;
    meridia::MeridiaLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 480 };
    std::unique_ptr<juce::FileChooser> activeChooser;

    // Top bar (Normal & Expanded floating bar)
    juce::Label brandPrefix;
    juce::Label brandName;
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton presetNameBtn { "Clean vocal air" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton slotABtn { "A" };
    juce::TextButton slotBBtn { "B" };
    juce::TextButton copyBtn { "Copy" };
    meridia::VectorIconButton undoBtn { meridia::IconType::Undo, "Undo" };
    meridia::VectorIconButton redoBtn { meridia::IconType::Redo, "Redo" };
    meridia::VectorIconButton fileMenuBtn { meridia::IconType::FileIO, "Curve / Presets" };
    meridia::VectorIconButton matchMenuBtn { meridia::IconType::Match, "EQ Match" };
    juce::TextButton deltaBtn { "Delta" };
    juce::TextButton snapBtn { "Snap" };
    juce::TextButton freezeBtn { "Frz" };
    juce::TextButton lpBtn { "LP" };
    juce::ComboBox resBox;
    juce::ComboBox osBox;
    juce::Label cpuLabel;
    meridia::VectorIconButton expandBtn { meridia::IconType::Expand, "Expand" };
    meridia::VectorIconButton helpBtn { meridia::IconType::Help, "Onboarding" };
    meridia::BypassPowerButton bypassBtn;

    // Main visual area
    EQCanvas eqCanvas;
    LevelMeterCard levelCard;
    OnboardingBanner onboardingBanner;

    // Bottom card tab selectors
    juce::TextButton tabBandBtn { "Band" };
    juce::TextButton tabDynBtn { "Dynamics" };
    juce::TextButton tabRoutingBtn { "Routing" };
    BottomTab activeTab = BottomTab::Band;

    // Band tab controls
    EditableKnob kFreq, kGain, kQ;
    std::array<juce::TextButton, 8> filterTypeBtns;
    juce::ComboBox slopeBox;
    juce::TextButton bandSoloBtn { "Solo" };
    juce::TextButton bandBypassBtn { "Bypass" };
    juce::TextButton bandPhaseBtn { "Phase" };

    // Dynamics tab controls
    EditableKnob kThresh, kRange, kAttack, kRelease;
    meridia::PillSwitch dynToggle { "Dynamic EQ", meridia::Colours::mint };
    meridia::PillSwitch extScToggle { "Ext SC", meridia::Colours::mint };
    meridia::PillSwitch softClipToggle { "Soft Clip", meridia::Colours::amber };
    meridia::PillSwitch gainMatchToggle { "Gain Match", meridia::Colours::amber };
    juce::Label extScLedLabel;
    juce::Label dynGrReadout;

    // Routing tab controls (includes Phase 3 Auto-Bypass on silence)
    std::array<juce::TextButton, 5> channelBtns;
    meridia::PillSwitch autoGainToggle { "Auto Gain", meridia::Colours::amber };
    meridia::PillSwitch globalPhaseToggle { "Global Phase", meridia::Colours::amber };
    meridia::PillSwitch msOverlayToggle { "M/S Overlay", meridia::Colours::mint };
    juce::ComboBox analyzerBox;
    meridia::PillSwitch autoBypassToggle { "Auto-Bypass", meridia::Colours::mint };
    juce::Slider abThreshSlider;
    juce::Label abThreshValLabel;
    juce::Slider abHoldSlider;
    juce::Label abHoldValLabel;

    // Always-visible master sliders
    juce::Label outputTitleLabel, outputValLabel;
    juce::Slider outputSlider;
    juce::Label mixTitleLabel, mixValLabel;
    juce::Slider mixSlider;

    // Global attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> deltaAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> snapAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lpAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> resAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> globalPhaseAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> msOverlayAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> analyzerAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoBypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> abThreshAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> abHoldAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAtt;

    // Active-band dynamic attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> threshAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rangeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> relAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dynAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> softClipAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gainMatchAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bBypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bPhaseAtt;

    int selectedBand = 3;
    int cpuRefreshTick = 0;
    int copyFeedbackTicks = 0;
    bool isExpanded = false;
    int normalWidth = 1040;
    int normalHeight = 600;
    juce::Rectangle<int> bottomCardBounds;
    juce::Rectangle<int> topBarBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeridiaAudioProcessorEditor)
};
