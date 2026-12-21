#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "DynamicEQ.h"
#include "Analyzer.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

class MeridiaAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr size_t kMaxUndoSteps = 64;

    MeridiaAudioProcessor();
    ~MeridiaAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.08; }

    int getNumPrograms() override { return static_cast<int> (meridia::getFactoryPresets().size()); }
    int getCurrentProgram() override { return currentProgramIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::UndoManager undoManager;

    // Real A/B state comparison (persisted in DAW state)
    void setABSlot (bool useB);
    bool isUsingSlotB() const noexcept { return usingSlotB; }
    void copyActiveToOtherAB();

    // Phase 3: 64-step visual Undo/Redo curve history
    void pushUndoSnapshot();
    bool performUndo();
    bool performRedo();
    bool canUndo() const noexcept { return ! undoStack.empty(); }
    bool canRedo() const noexcept { return ! redoStack.empty(); }
    size_t getUndoCount() const noexcept { return undoStack.size(); }
    size_t getRedoCount() const noexcept { return redoStack.size(); }

    // Phase 3: Independent .keq (JSON) EQ curve Export/Import
    bool exportCurveToKeq (const juce::File& file) const;
    bool importCurveFromKeq (const juce::File& file);

    // Phase 3: EQ Matching (reuses SpectrumAnalyzer FFT — zero duplicate FFT code)
    void captureCurrentAsReference();
    bool loadReferenceAudioFile (const juce::File& file);
    bool exportReferenceCurve (const juce::File& file) const;
    bool importReferenceCurve (const juce::File& file);
    bool applyEqMatch (float intensity01 = 0.75f);
    void clearReferenceCurve();
    bool hasReferenceCurve() const noexcept { return refCurveValid; }
    const std::array<float, meridia::SpectrumAnalyzer::kDisplayBins>& getReferenceCurveDb() const noexcept { return refCurveDb; }
    juce::String getReferenceLabel() const { return refCurveLabel; }

    // Phase 3: Local folder User Presets
    juce::File getDefaultUserPresetsFolder() const;
    juce::File getUserPresetsFolder() const;
    void setUserPresetsFolder (const juce::File& folder);
    bool saveUserPreset (const juce::String& name);
    bool loadUserPresetFile (const juce::File& file);
    juce::Array<juce::File> listUserPresetFiles() const;

    // Phase 3: Persistent first-run onboarding state
    bool isOnboardingDismissed() const;
    void setOnboardingDismissed (bool dismissed);

    // Metering / telemetry atomics
    float getInputPeakDb() const noexcept { return inputPeakDb.load (std::memory_order_relaxed); }
    float getOutputPeakDb() const noexcept { return outputPeakDb.load (std::memory_order_relaxed); }
    float getCpuPercent() const noexcept { return cpuPercent.load (std::memory_order_relaxed); }
    bool isExtSidechainConnected() const noexcept { return extScConnected.load (std::memory_order_relaxed); }
    bool isAutoBypassed() const noexcept { return autoBypassActive.load (std::memory_order_relaxed); }

    meridia::SpectrumAnalyzer& getPreAnalyzer() noexcept { return preAnalyzer; }
    meridia::SpectrumAnalyzer& getPostAnalyzer() noexcept { return postAnalyzer; }
    meridia::SpectrumAnalyzer& getMidAnalyzer() noexcept { return midAnalyzer; }
    meridia::SpectrumAnalyzer& getSideAnalyzer() noexcept { return sideAnalyzer; }
    const meridia::DynamicEQEngine& getEqEngine() const noexcept { return eqEngine; }
    double getSampleRateHz() const noexcept { return hostSampleRate; }

private:
    struct BandParamPtrs
    {
        std::atomic<float>* enabled = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::atomic<float>* solo = nullptr;
        std::atomic<float>* phase = nullptr;
        std::atomic<float>* dyn = nullptr;
        std::atomic<float>* extSC = nullptr;
        std::atomic<float>* softClip = nullptr;
        std::atomic<float>* gainMatch = nullptr;
        std::atomic<float>* freq = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* slope = nullptr;
        std::atomic<float>* ch = nullptr;
        std::atomic<float>* thresh = nullptr;
        std::atomic<float>* range = nullptr;
        std::atomic<float>* att = nullptr;
        std::atomic<float>* rel = nullptr;
    };

    void cacheParameterPointers();
    void setParamPlain (const juce::String& id, float plainVal);
    void applyLatency (int osMode, bool linPhase);
    void restoreStatePreservingWindow (const juce::ValueTree& incoming);
    juce::PropertiesFile::Options makeSettingsOptions() const;

    double hostSampleRate = 48000.0;
    int lastOversamplingMode = 0;
    bool lastLinearPhase = false;
    int currentProgramIndex = 0;
    int silenceCounterSamples = 0;

    meridia::DynamicEQEngine eqEngine;
    std::unique_ptr<juce::dsp::Oversampling<double>> os2x;
    std::unique_ptr<juce::dsp::Oversampling<double>> os4x;
    juce::AudioBuffer<double> doubleBuffer;
    juce::AudioBuffer<double> dryBuffer;
    juce::AudioBuffer<double> scDoubleBuffer;

    meridia::SpectrumAnalyzer preAnalyzer;
    meridia::SpectrumAnalyzer postAnalyzer;
    meridia::SpectrumAnalyzer midAnalyzer;
    meridia::SpectrumAnalyzer sideAnalyzer;

    std::array<BandParamPtrs, meridia::kMaxBands> bandPtrs {};
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pAutoGain = nullptr;
    std::atomic<float>* pGlobalPhase = nullptr;
    std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pOversampling = nullptr;
    std::atomic<float>* pLinearPhase = nullptr;
    std::atomic<float>* pDeltaListen = nullptr;
    std::atomic<float>* pAnalyzerMode = nullptr;
    std::atomic<float>* pAnalyzerFreeze = nullptr;
    std::atomic<float>* pAnalyzerRes = nullptr;
    std::atomic<float>* pAutoBypassOn = nullptr;
    std::atomic<float>* pAutoBypassThresh = nullptr;
    std::atomic<float>* pAutoBypassHoldMs = nullptr;

    juce::SmoothedValue<double> outputGainSmooth;
    juce::SmoothedValue<double> mixSmooth;
    juce::SmoothedValue<double> bypassSmooth;

    double kPreInL = 0.0, kPreInR = 0.0;
    double kPreOutL = 0.0, kPreOutR = 0.0;
    double rmsIn = 0.0;
    double rmsOut = 0.0;
    double autoGainSmooth = 1.0;

    std::atomic<float> inputPeakDb { -90.0f };
    std::atomic<float> outputPeakDb { -90.0f };
    std::atomic<float> cpuPercent { 0.0f };
    std::atomic<bool> extScConnected { false };
    std::atomic<bool> autoBypassActive { false };

    juce::ValueTree stateA;
    juce::ValueTree stateB;
    bool usingSlotB = false;

    std::vector<juce::ValueTree> undoStack;
    std::vector<juce::ValueTree> redoStack;

    std::array<float, meridia::SpectrumAnalyzer::kDisplayBins> refCurveDb {};
    bool refCurveValid = false;
    juce::String refCurveLabel;

    juce::File customUserPresetsFolder;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeridiaAudioProcessor)
};
