#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace meridia
{

inline constexpr int kMaxBands = 8;

enum class FilterType : int
{
    LowShelf = 0,
    HighShelf,
    Bell,
    Notch,
    LowPass,
    HighPass,
    Tilt,
    AllPass
};

enum class SlopeMode : int
{
    dB6 = 0,
    dB12,
    dB24,
    dB48
};

enum class ChannelRoute : int
{
    Stereo = 0,
    Mid,
    Side,
    Left,
    Right
};

struct BandPresetData
{
    bool enabled = false;
    bool bypass = false;
    bool solo = false;
    bool phaseInvert = false;
    bool dynamicOn = false;
    bool extSidechain = false;
    bool softClip = true;
    bool gainMatch = false;
    float freqHz = 1000.0f;
    float gainDb = 0.0f;
    float q = 1.0f;
    int type = static_cast<int> (FilterType::Bell);
    int slope = static_cast<int> (SlopeMode::dB12);
    int channel = static_cast<int> (ChannelRoute::Stereo);
    float thresholdDb = -18.0f;
    float rangeDb = -6.0f;
    float attackMs = 15.0f;
    float releaseMs = 140.0f;
};

struct FactoryPreset
{
    const char* name;
    float outputDb;
    float mixPct;
    bool autoGain;
    bool globalPhase;
    std::array<BandPresetData, kMaxBands> bands;
};

juce::String bandParamId (int bandIndex, const juce::String& suffix);

const juce::StringArray& getFilterTypeNames();
const juce::StringArray& getSlopeNames();
const juce::StringArray& getChannelNames();
const std::array<FactoryPreset, 6>& getFactoryPresets();

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Formatting & musical-note snap helpers
juce::String formatFrequency (float hz);
juce::String formatDb (float db, bool showPlus = true);
juce::String formatMs (float ms);
float snapFrequencyToMusicalOrStd (float hz);
juce::String getNearestNoteName (float hz);

} // namespace meridia
