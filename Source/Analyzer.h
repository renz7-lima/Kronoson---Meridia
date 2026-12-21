#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

namespace meridia
{

// Phase 3 lock-free multi-resolution FFT analyzer (1024 / 2048 / 4096) with Hann window,
// Freeze, spectrum export, and reusable reference-audio FFT analysis for EQ Matching.
class SpectrumAnalyzer
{
public:
    static constexpr int kMaxOrder = 12; // 4096 max FFT
    static constexpr int kMaxFftSize = 1 << kMaxOrder;
    static constexpr int kRingSize = kMaxFftSize * 2;
    static constexpr int kDisplayBins = 256;

    SpectrumAnalyzer();

    void setSampleRate (double sr) noexcept;
    void setResolution (int mode) noexcept; // 0=Low(1024), 1=Med(2048), 2=High(4096)
    void setFrozen (bool shouldFreeze) noexcept { frozen.store (shouldFreeze, std::memory_order_relaxed); }
    bool isFrozen() const noexcept { return frozen.load (std::memory_order_relaxed); }
    void reset() noexcept;

    // Audio thread: zero locks, zero heap allocations.
    void pushSample (float monoSample) noexcept;

    // UI thread: updates smoothed spectrum unless frozen.
    void updateSpectrum();

    float getMagnitudeDbAtNormalizedX (float normX) const noexcept;

    // Phase 3: Reuse FFT spectrum for EQ Matching & curve capture (no duplicated FFT code).
    void copySpectrumDb (std::array<float, kDisplayBins>& dest) const noexcept;
    void computeSpectrumFromBuffer (const juce::AudioBuffer<float>& buffer,
                                    double sourceSampleRate,
                                    std::array<float, kDisplayBins>& outAvgDb);

private:
    void mapFftMagnitudesToBins (const float* fftMagData, int fftSize, double sr,
                                 std::array<float, kDisplayBins>& outDb) const noexcept;

    juce::dsp::FFT fftLow;   // order 10 (1024)
    juce::dsp::FFT fftMed;   // order 11 (2048)
    juce::dsp::FFT fftHigh;  // order 12 (4096)

    juce::dsp::WindowingFunction<float> winLow;
    juce::dsp::WindowingFunction<float> winMed;
    juce::dsp::WindowingFunction<float> winHigh;

    std::array<float, kRingSize> ringBuffer {};
    std::atomic<size_t> writePos { 0 };
    std::atomic<int> resolutionMode { 1 };
    std::atomic<bool> frozen { false };

    std::array<float, kMaxFftSize * 2> fftWork {};
    std::array<float, kDisplayBins> smoothedDb {};
    double sampleRate = 48000.0;
};

} // namespace meridia
