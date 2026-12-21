#include "Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace meridia
{

juce::String bandParamId (int bandIndex, const juce::String& suffix)
{
    return "b" + juce::String (bandIndex + 1) + "_" + suffix;
}

const juce::StringArray& getFilterTypeNames()
{
    static const juce::StringArray names {
        "Low shelf", "High shelf", "Bell", "Notch", "Low pass", "High pass", "Tilt", "All-pass"
    };
    return names;
}

const juce::StringArray& getSlopeNames()
{
    static const juce::StringArray names {
        "6 dB/oct", "12 dB/oct", "24 dB/oct", "48 dB/oct"
    };
    return names;
}

const juce::StringArray& getChannelNames()
{
    static const juce::StringArray names {
        "Stereo", "Mid", "Side", "L", "R"
    };
    return names;
}

const std::array<FactoryPreset, 6>& getFactoryPresets()
{
    static const std::array<FactoryPreset, 6> presets = {{
        {
            "Clean vocal air", -0.5f, 100.0f, false, false,
            {{
                { true,  false, false, false, false, false, true, false,   90.0f,  1.8f, 0.70f, 0, 1, 0, -20.0f, -4.0f, 15.0f, 120.0f },
                { true,  false, false, false, true,  false, true, false,  295.0f, -2.5f, 1.80f, 2, 1, 0, -18.0f, -4.5f, 12.0f, 110.0f },
                { true,  false, false, false, false, false, true, false, 2600.0f,  1.6f, 1.00f, 2, 1, 1, -18.0f, -3.5f, 10.0f, 120.0f },
                { true,  false, false, false, true,  false, true, false, 8200.0f,  3.5f, 1.20f, 2, 1, 0, -20.0f, -4.0f,  8.0f,  95.0f },
                { false, false, false, false, false, false, true, false,  120.0f,  0.0f, 1.00f, 5, 2, 0, -24.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  600.0f,  0.0f, 1.50f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 4500.0f,  0.0f, 1.50f, 2, 1, 0, -18.0f, -6.0f, 10.0f, 120.0f },
                { false, false, false, false, false, false, true, false,14000.0f,  0.0f, 0.70f, 1, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f }
            }}
        },
        {
            "Init flat", 0.0f, 100.0f, false, false,
            {{
                { true,  false, false, false, false, false, true, false,  100.0f,  0.0f, 0.71f, 0, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false,  400.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false, 2000.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false, 8000.0f,  0.0f, 0.71f, 1, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  180.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  900.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 4000.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,12000.0f,  0.0f, 0.71f, 1, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f }
            }}
        },
        {
            "Mastering tilt sheen", 0.0f, 100.0f, true, false,
            {{
                { true,  false, false, false, false, false, true, false,   30.0f,  0.0f, 0.71f, 5, 1, 2, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false,  950.0f,  2.2f, 0.65f, 6, 1, 0, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, true,  false, true, true,  3200.0f,  0.0f, 2.20f, 2, 1, 0, -22.0f, -3.5f,  8.0f, 110.0f },
                { true,  false, false, false, false, false, true, false,11000.0f,  1.2f, 0.70f, 1, 1, 2, -18.0f, -4.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  180.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  900.0f,  0.0f, 1.00f, 7, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 4800.0f,  0.0f, 1.50f, 2, 1, 0, -18.0f, -6.0f, 12.0f, 110.0f },
                { false, false, false, false, false, false, true, false,16500.0f,  0.0f, 0.71f, 4, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f }
            }}
        },
        {
            "Vocal duck Ext-SC", 0.0f, 100.0f, false, false,
            {{
                { true,  false, false, false, false, false, true, false,   80.0f,  0.0f, 0.71f, 5, 2, 0, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, true,  true,  true, false,  280.0f,  0.0f, 1.40f, 2, 1, 1, -24.0f, -4.5f,  8.0f, 140.0f },
                { true,  false, false, false, true,  true,  true, false, 2400.0f,  0.0f, 1.15f, 2, 1, 1, -26.0f, -5.5f,  5.0f, 120.0f },
                { true,  false, false, false, false, false, true, false, 9500.0f,  1.8f, 0.70f, 1, 1, 2, -18.0f, -4.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  180.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  900.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 4000.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,12000.0f,  0.0f, 0.71f, 1, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f }
            }}
        },
        {
            "Mid-Side polish", -0.3f, 100.0f, true, false,
            {{
                { true,  false, false, false, false, false, true, false,  110.0f,  0.0f, 0.71f, 5, 2, 2, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false,   85.0f,  1.5f, 0.75f, 0, 1, 1, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false, 1800.0f,  1.0f, 0.90f, 2, 1, 1, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false, 9500.0f,  2.8f, 0.65f, 1, 1, 2, -18.0f, -4.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  280.0f,  0.0f, 1.40f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 3500.0f,  0.0f, 1.50f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 6500.0f,  0.0f, 1.50f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,14000.0f,  0.0f, 0.71f, 1, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f }
            }}
        },
        {
            "Phase align All-Pass", 0.0f, 100.0f, false, false,
            {{
                { true,  false, false, false, false, false, true, false,   95.0f,  0.0f, 1.20f, 7, 1, 0, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, true,  false, true, true,   240.0f, -1.5f, 1.60f, 2, 1, 0, -20.0f, -4.0f, 12.0f, 110.0f },
                { true,  false, false, false, false, false, true, false, 2000.0f,  0.0f, 0.80f, 7, 1, 2, -18.0f, -4.0f, 15.0f, 140.0f },
                { true,  false, false, false, false, false, true, false, 8000.0f,  1.5f, 0.71f, 1, 1, 0, -18.0f, -4.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  180.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,  900.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false, 4000.0f,  0.0f, 1.00f, 2, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f },
                { false, false, false, false, false, false, true, false,12000.0f,  0.0f, 0.71f, 1, 1, 0, -18.0f, -6.0f, 15.0f, 140.0f }
            }}
        }
    }};
    return presets;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const auto& initPreset = getFactoryPresets()[0];

    auto freqRange = juce::NormalisableRange<float> (20.0f, 20000.0f, 0.1f);
    freqRange.setSkewForCentre (632.0f);

    auto qRange = juce::NormalisableRange<float> (0.1f, 18.0f, 0.01f);
    qRange.setSkewForCentre (1.2f);

    auto attRange = juce::NormalisableRange<float> (0.5f, 200.0f, 0.1f);
    attRange.setSkewForCentre (18.0f);

    auto relRange = juce::NormalisableRange<float> (10.0f, 1000.0f, 0.5f);
    relRange.setSkewForCentre (120.0f);

    for (int i = 0; i < kMaxBands; ++i)
    {
        const auto& b = initPreset.bands[static_cast<size_t> (i)];
        const juce::String prefix = "Band " + juce::String (i + 1) + " ";

        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "enabled"), 1 }, prefix + "Enabled", b.enabled));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "bypass"), 1 }, prefix + "Bypass", b.bypass));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "solo"), 1 }, prefix + "Solo", b.solo));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "phase"), 1 }, prefix + "Phase", b.phaseInvert));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "dyn"), 1 }, prefix + "Dynamic", b.dynamicOn));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "extSC"), 1 }, prefix + "External SC", b.extSidechain));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "softClip"), 1 }, prefix + "Soft Clip", b.softClip));
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bandParamId (i, "gainMatch"), 1 }, prefix + "Gain Match", b.gainMatch));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "freq"), 1 }, prefix + "Freq", freqRange, b.freqHz,
            juce::AudioParameterFloatAttributes().withLabel ("Hz")));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "gain"), 1 }, prefix + "Gain",
            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.05f), b.gainDb,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "q"), 1 }, prefix + "Q", qRange, b.q));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { bandParamId (i, "type"), 1 }, prefix + "Type", getFilterTypeNames(), b.type));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { bandParamId (i, "slope"), 1 }, prefix + "Slope", getSlopeNames(), b.slope));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { bandParamId (i, "ch"), 1 }, prefix + "Channel", getChannelNames(), b.channel));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "thresh"), 1 }, prefix + "Threshold",
            juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), b.thresholdDb,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "range"), 1 }, prefix + "Range",
            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), b.rangeDb,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "att"), 1 }, prefix + "Attack", attRange, b.attackMs,
            juce::AudioParameterFloatAttributes().withLabel ("ms")));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bandParamId (i, "rel"), 1 }, prefix + "Release", relRange, b.releaseMs,
            juce::AudioParameterFloatAttributes().withLabel ("ms")));
    }

    // Global Phase 1 + Phase 2 parameters
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), initPreset.outputDb,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), initPreset.mixPct,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "autoGain", 1 }, "Auto Gain", initPreset.autoGain));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "globalPhase", 1 }, "Global Phase", initPreset.globalPhase));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "analyzerMode", 1 }, "Analyzer",
        juce::StringArray { "Post", "Pre" }, 0));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "oversampling", 1 }, "Oversampling",
        juce::StringArray { "1x", "2x", "4x" }, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "deltaListen", 1 }, "Delta Listen", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "noteSnap", 1 }, "Note Snap", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "analyzerFreeze", 1 }, "Analyzer Freeze", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "analyzerRes", 1 }, "Analyzer Res",
        juce::StringArray { "Low", "Med", "High" }, 1));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "analyzerMS", 1 }, "Analyzer M/S", false));

    // Phase 3 global mastering, CPU auto-bypass, and expanded UI state
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "linearPhase", 1 }, "Linear Phase", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "autoBypassOn", 1 }, "Auto Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "autoBypassThresh", 1 }, "Auto Bypass Thresh",
        juce::NormalisableRange<float> (-96.0f, -40.0f, 1.0f), -72.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "autoBypassHoldMs", 1 }, "Auto Bypass Hold",
        juce::NormalisableRange<float> (50.0f, 2000.0f, 10.0f), 400.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "expandedMode", 1 }, "Expanded Mode", false));

    return layout;
}

juce::String formatFrequency (float hz)
{
    if (hz >= 1000.0f)
        return juce::String (hz / 1000.0f, 1) + " kHz";
    return juce::String (static_cast<int> (std::lround (hz))) + " Hz";
}

juce::String formatDb (float db, bool showPlus)
{
    if (std::abs (db) < 0.05f)
        return "0.0 dB";
    const juce::String sign = (db > 0.0f && showPlus) ? "+" : "";
    return sign + juce::String (db, 1) + " dB";
}

juce::String formatMs (float ms)
{
    if (ms >= 100.0f)
        return juce::String (static_cast<int> (std::lround (ms))) + " ms";
    return juce::String (ms, 1) + " ms";
}

float snapFrequencyToMusicalOrStd (float hz)
{
    const float f = std::clamp (hz, 20.0f, 20000.0f);
    const double midi = std::round (69.0 + 12.0 * std::log2 (static_cast<double> (f) / 440.0));
    const float noteHz = static_cast<float> (440.0 * std::pow (2.0, (midi - 69.0) / 12.0));

    static const std::array<float, 31> stdFreqs = {
        20.0f, 25.0f, 31.5f, 40.0f, 50.0f, 63.0f, 80.0f, 100.0f, 125.0f, 160.0f,
        200.0f, 250.0f, 315.0f, 400.0f, 500.0f, 630.0f, 800.0f, 1000.0f, 1250.0f, 1600.0f,
        2000.0f, 2500.0f, 3150.0f, 4000.0f, 5000.0f, 6300.0f, 8000.0f, 10000.0f, 12500.0f, 16000.0f, 20000.0f
    };

    float bestStd = stdFreqs[0];
    float bestDist = std::abs (std::log2 (f / bestStd));
    for (float sf : stdFreqs)
    {
        const float d = std::abs (std::log2 (f / sf));
        if (d < bestDist)
        {
            bestDist = d;
            bestStd = sf;
        }
    }

    const float noteDist = std::abs (std::log2 (f / noteHz));
    return (noteDist <= bestDist) ? std::clamp (noteHz, 20.0f, 20000.0f) : bestStd;
}

juce::String getNearestNoteName (float hz)
{
    static const std::array<const char*, 12> noteNames = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int midi = static_cast<int> (std::lround (69.0 + 12.0 * std::log2 (static_cast<double> (std::clamp (hz, 20.0f, 20000.0f)) / 440.0)));
    const int note = ((midi % 12) + 12) % 12;
    const int octave = (midi / 12) - 1;
    return juce::String (noteNames[static_cast<size_t> (note)]) + juce::String (octave);
}

} // namespace meridia
