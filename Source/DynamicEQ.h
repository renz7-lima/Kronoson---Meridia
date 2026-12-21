#pragma once

#include "Parameters.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>

namespace meridia
{

struct BandRuntimeParams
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

struct Biquad64
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    void reset() noexcept { z1 = 0.0; z2 = 0.0; }

    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    double magnitudeAt (double omega) const noexcept
    {
        const double cosW = std::cos (omega);
        const double sinW = std::sin (omega);
        const double cos2W = std::cos (2.0 * omega);
        const double sin2W = std::sin (2.0 * omega);

        const std::complex<double> num (b0 + b1 * cosW + b2 * cos2W,
                                        -(b1 * sinW + b2 * sin2W));
        const std::complex<double> den (1.0 + a1 * cosW + a2 * cos2W,
                                        -(a1 * sinW + a2 * sin2W));
        const double denom = std::abs (den);
        if (denom < 1.0e-12)
            return 1.0;
        return std::abs (num) / denom;
    }

    static Biquad64 makeFilter (FilterType type, double sampleRate, double freqHz,
                                double gainDb, double q, bool firstOrderOnly) noexcept;
    static Biquad64 makeBandPass (double sampleRate, double freqHz, double q) noexcept;
};

// Phase 3: Zero-allocation Linear-Phase FIR overlap-add mastering convolver.
// Uses a 1025-tap symmetric FIR (centered at 512) + 512-sample hop => exact 1024-sample PDC.
class LinearPhaseConvolver
{
public:
    static constexpr int kFftOrder = 11; // 2048
    static constexpr int kFftSize = 1 << kFftOrder;
    static constexpr int kFirLen = 1025;
    static constexpr int kFirHalf = 512;
    static constexpr int kHop = 512;
    static constexpr int kLatencySamples = kHop + kFirHalf; // 1024 exact

    LinearPhaseConvolver();

    void prepare (double sampleRate) noexcept;
    void reset() noexcept;

    // Rebuilds symmetric FIR frequency spectrum from arbitrary magnitude curve (dB).
    template <typename MagFn>
    void rebuildKernel (MagFn&& magnitudeDbAtHz) noexcept
    {
        const double sr = std::max (8000.0, sampleRate);

        // 1) Symmetric real-valued zero-phase spectrum
        for (int k = 0; k <= kFftSize / 2; ++k)
        {
            const double freq = (static_cast<double> (k) * sr) / static_cast<double> (kFftSize);
            const double db = magnitudeDbAtHz (std::clamp (freq, 10.0, sr * 0.495));
            const float lin = static_cast<float> (std::pow (10.0, std::clamp (db, -48.0, 36.0) / 20.0));
            const auto c = std::complex<float> (lin, 0.0f);
            workFreq[static_cast<size_t> (k)] = c;
            if (k > 0 && k < kFftSize / 2)
                workFreq[static_cast<size_t> (kFftSize - k)] = c;
        }

        // 2) Inverse FFT -> circular shift by kFirHalf -> Hann window for clean linear phase
        fft.perform (workFreq.data(), workTime.data(), true);

        workFreq.fill ({ 0.0f, 0.0f });
        for (int n = 0; n < kFirLen; ++n)
        {
            const int srcIdx = (n - kFirHalf + kFftSize) & (kFftSize - 1);
            const float win = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi
                                                       * static_cast<float> (n)
                                                       / static_cast<float> (kFirLen - 1)));
            workFreq[static_cast<size_t> (n)] = std::complex<float> (workTime[static_cast<size_t> (srcIdx)].real() * win, 0.0f);
        }

        // 3) Forward FFT of causal linear-phase FIR
        fft.perform (workFreq.data(), firSpectrum.data(), false);
    }

    void processStereoSample (double& left, double& right) noexcept;

private:
    void processHop() noexcept;

    juce::dsp::FFT fft;
    double sampleRate = 48000.0;

    std::array<std::complex<float>, kFftSize> workFreq {};
    std::array<std::complex<float>, kFftSize> workTime {};
    std::array<std::complex<float>, kFftSize> firSpectrum {};
    std::array<std::complex<float>, kFftSize> sigFreq {};
    std::array<std::complex<float>, kFftSize> sigTime {};

    std::array<float, kHop> inBufL {};
    std::array<float, kHop> inBufR {};
    std::array<float, kFftSize> olaL {};
    std::array<float, kFftSize> olaR {};
    std::array<float, kHop> outBufL {};
    std::array<float, kHop> outBufR {};
    int hopPos = 0;
};

class DynamicBand
{
public:
    static constexpr int kMaxStages = 4;

    void prepare (double sr) noexcept;
    void reset() noexcept;
    void updateParams (const BandRuntimeParams& p) noexcept;

    inline bool isActive() const noexcept { return params.enabled && ! params.bypass; }
    inline bool isSolo() const noexcept { return params.enabled && ! params.bypass && params.solo; }
    inline const BandRuntimeParams& getParams() const noexcept { return params; }

    float getDynamicDeltaDb() const noexcept { return dynamicDeltaDb.load (std::memory_order_relaxed); }

    void processStereoSample (double& left, double& right,
                              double extScL, double extScR, bool hasExtSc) noexcept;
    void processSoloAudition (double& left, double& right) noexcept;

    double getResponseMagnitudeDb (double freqHz, bool includeDynamicDelta) const noexcept;

private:
    void recomputeFilters (double effectiveGainDb) noexcept;
    void recomputeSidechain() noexcept;
    static inline double applySoftClip (double x) noexcept;

    double sampleRate = 48000.0;
    BandRuntimeParams params;

    int activeStages = 1;
    std::array<Biquad64, kMaxStages> filterL {};
    std::array<Biquad64, kMaxStages> filterR {};
    std::array<Biquad64, kMaxStages> displayFilter {};

    Biquad64 scFilterL {};
    Biquad64 scFilterR {};
    Biquad64 soloFilterL {};
    Biquad64 soloFilterR {};

    double envelope = 0.0;
    double attackCoeff = 0.01;
    double releaseCoeff = 0.001;
    double lastAppliedGainDb = 0.0;
    int coeffUpdateCounter = 0;

    double bandRmsIn = 0.0;
    double bandRmsOut = 0.0;
    double bandGainMatch = 1.0;

    std::atomic<float> dynamicDeltaDb { 0.0f };
};

class DynamicEQEngine
{
public:
    void prepare (double sr) noexcept;
    void reset() noexcept;

    void setBandParams (int index, const BandRuntimeParams& p) noexcept;
    void setGlobalPhaseInvert (bool invert) noexcept { globalPhaseInvert = invert; }
    void setLinearPhaseEnabled (bool enabled) noexcept;
    bool isLinearPhaseEnabled() const noexcept { return linearPhaseOn; }
    static constexpr int getLinearPhaseLatencySamples() noexcept { return LinearPhaseConvolver::kLatencySamples; }

    void processStereoSample (double& left, double& right,
                              double extScL = 0.0, double extScR = 0.0,
                              bool hasExtSc = false) noexcept;

    float getBandDynamicDeltaDb (int index) const noexcept;
    double getBandMagnitudeDb (int index, double freqHz, bool includeDynamic) const noexcept;
    double getCompositeMagnitudeDb (double freqHz, bool includeDynamic) const noexcept;

    bool hasAnySolo() const noexcept;

private:
    void rebuildLinearPhaseIfNeeded() noexcept;

    double sampleRate = 48000.0;
    bool globalPhaseInvert = false;
    bool linearPhaseOn = false;
    bool firDirty = true;
    int firRebuildCooldown = 0;

    std::array<DynamicBand, kMaxBands> bands {};
    LinearPhaseConvolver linearConvolver;
};

} // namespace meridia
