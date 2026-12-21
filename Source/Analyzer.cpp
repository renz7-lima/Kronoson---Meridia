#include "Analyzer.h"
#include <algorithm>
#include <cmath>

namespace meridia
{

SpectrumAnalyzer::SpectrumAnalyzer()
    : fftLow  (10),
      fftMed  (11),
      fftHigh (12),
      winLow  (1024, juce::dsp::WindowingFunction<float>::hann),
      winMed  (2048, juce::dsp::WindowingFunction<float>::hann),
      winHigh (4096, juce::dsp::WindowingFunction<float>::hann)
{
    reset();
}

void SpectrumAnalyzer::setSampleRate (double sr) noexcept
{
    sampleRate = std::max (8000.0, sr);
}

void SpectrumAnalyzer::setResolution (int mode) noexcept
{
    resolutionMode.store (std::clamp (mode, 0, 2), std::memory_order_relaxed);
}

void SpectrumAnalyzer::reset() noexcept
{
    ringBuffer.fill (0.0f);
    fftWork.fill (0.0f);
    smoothedDb.fill (-90.0f);
    writePos.store (0, std::memory_order_relaxed);
}

void SpectrumAnalyzer::pushSample (float monoSample) noexcept
{
    const size_t pos = writePos.load (std::memory_order_relaxed);
    ringBuffer[pos] = monoSample;
    writePos.store ((pos + 1) & (kRingSize - 1), std::memory_order_release);
}

void SpectrumAnalyzer::mapFftMagnitudesToBins (const float* fftMagData, int fftSize, double sr,
                                               std::array<float, kDisplayBins>& outDb) const noexcept
{
    constexpr float kMinFreq = 20.0f;
    constexpr float kMaxFreq = 20000.0f;
    const float nyquist = static_cast<float> (std::max (8000.0, sr) * 0.5);
    const float normScale = 2.0f / static_cast<float> (fftSize);
    const int halfBins = fftSize / 2;

    for (int b = 0; b < kDisplayBins; ++b)
    {
        const float t0 = static_cast<float> (b) / static_cast<float> (kDisplayBins);
        const float t1 = static_cast<float> (b + 1) / static_cast<float> (kDisplayBins);

        const float f0 = kMinFreq * std::pow (kMaxFreq / kMinFreq, t0);
        const float f1 = kMinFreq * std::pow (kMaxFreq / kMinFreq, t1);

        int idx0 = static_cast<int> (std::floor (f0 / nyquist * static_cast<float> (halfBins)));
        int idx1 = static_cast<int> (std::ceil  (f1 / nyquist * static_cast<float> (halfBins)));
        idx0 = std::clamp (idx0, 1, halfBins - 1);
        idx1 = std::clamp (std::max (idx0, idx1), 1, halfBins - 1);

        float peakMag = 0.0f;
        for (int k = idx0; k <= idx1; ++k)
            peakMag = std::max (peakMag, fftMagData[k]);

        const float db = 20.0f * std::log10 (std::max (1.0e-5f, peakMag * normScale));
        outDb[static_cast<size_t> (b)] = std::clamp (db, -90.0f, 6.0f);
    }
}

void SpectrumAnalyzer::updateSpectrum()
{
    if (frozen.load (std::memory_order_relaxed))
        return;

    const int res = resolutionMode.load (std::memory_order_relaxed);
    const int fftSize = (res == 0) ? 1024 : (res == 2) ? 4096 : 2048;

    const size_t head = writePos.load (std::memory_order_acquire);
    const size_t start = (head + kRingSize - static_cast<size_t> (fftSize)) & (kRingSize - 1);

    for (int i = 0; i < fftSize; ++i)
        fftWork[static_cast<size_t> (i)] = ringBuffer[(start + static_cast<size_t> (i)) & (kRingSize - 1)];
    for (int i = fftSize; i < fftSize * 2; ++i)
        fftWork[static_cast<size_t> (i)] = 0.0f;

    if (res == 0)
    {
        winLow.multiplyWithWindowingTable (fftWork.data(), 1024);
        fftLow.performFrequencyOnlyForwardTransform (fftWork.data());
    }
    else if (res == 2)
    {
        winHigh.multiplyWithWindowingTable (fftWork.data(), 4096);
        fftHigh.performFrequencyOnlyForwardTransform (fftWork.data());
    }
    else
    {
        winMed.multiplyWithWindowingTable (fftWork.data(), 2048);
        fftMed.performFrequencyOnlyForwardTransform (fftWork.data());
    }

    std::array<float, kDisplayBins> frameDb {};
    mapFftMagnitudesToBins (fftWork.data(), fftSize, sampleRate, frameDb);

    for (int b = 0; b < kDisplayBins; ++b)
    {
        const size_t idx = static_cast<size_t> (b);
        const float prev = smoothedDb[idx];
        const float clamped = frameDb[idx];
        const float coeff = (clamped > prev) ? 0.35f : 0.14f;
        smoothedDb[idx] = prev + coeff * (clamped - prev);
    }
}

float SpectrumAnalyzer::getMagnitudeDbAtNormalizedX (float normX) const noexcept
{
    const float clamped = std::clamp (normX, 0.0f, 1.0f);
    const float pos = clamped * static_cast<float> (kDisplayBins - 1);
    const int i0 = static_cast<int> (std::floor (pos));
    const int i1 = std::min (i0 + 1, kDisplayBins - 1);
    const float frac = pos - static_cast<float> (i0);
    return smoothedDb[static_cast<size_t> (i0)] * (1.0f - frac)
         + smoothedDb[static_cast<size_t> (i1)] * frac;
}

void SpectrumAnalyzer::copySpectrumDb (std::array<float, kDisplayBins>& dest) const noexcept
{
    dest = smoothedDb;
}

void SpectrumAnalyzer::computeSpectrumFromBuffer (const juce::AudioBuffer<float>& buffer,
                                                  double sourceSampleRate,
                                                  std::array<float, kDisplayBins>& outAvgDb)
{
    outAvgDb.fill (-90.0f);
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numSamples < 64 || numCh <= 0)
        return;

    constexpr int kSize = kMaxFftSize; // 4096-pt Hann FFT reused from Analyzer
    constexpr int kStep = 2048;
    std::array<float, kSize * 2> work {};
    std::array<double, kDisplayBins> accumDb {};
    std::array<float, kDisplayBins> frameDb {};
    accumDb.fill (0.0);

    const float* ch0 = buffer.getReadPointer (0);
    const float* ch1 = (numCh > 1) ? buffer.getReadPointer (1) : ch0;

    int frames = 0;
    const int maxFrames = 64; // Cap analysis time for instant UX on long WAV files
    const int totalHop = std::max (kStep, (numSamples - kSize) / maxFrames);

    for (int offset = 0; offset + kSize <= numSamples && frames < maxFrames; offset += totalHop)
    {
        for (int i = 0; i < kSize; ++i)
            work[static_cast<size_t> (i)] = 0.5f * (ch0[offset + i] + ch1[offset + i]);
        for (int i = kSize; i < kSize * 2; ++i)
            work[static_cast<size_t> (i)] = 0.0f;

        winHigh.multiplyWithWindowingTable (work.data(), kSize);
        fftHigh.performFrequencyOnlyForwardTransform (work.data());
        mapFftMagnitudesToBins (work.data(), kSize, sourceSampleRate, frameDb);

        for (int b = 0; b < kDisplayBins; ++b)
            accumDb[static_cast<size_t> (b)] += static_cast<double> (frameDb[static_cast<size_t> (b)]);
        ++frames;
    }

    // Short buffer fallback (< 4096 samples)
    if (frames == 0)
    {
        work.fill (0.0f);
        const int copyN = std::min (numSamples, kSize);
        for (int i = 0; i < copyN; ++i)
            work[static_cast<size_t> (i)] = 0.5f * (ch0[i] + ch1[i]);
        winHigh.multiplyWithWindowingTable (work.data(), kSize);
        fftHigh.performFrequencyOnlyForwardTransform (work.data());
        mapFftMagnitudesToBins (work.data(), kSize, sourceSampleRate, outAvgDb);
        return;
    }

    const double inv = 1.0 / static_cast<double> (frames);
    for (int b = 0; b < kDisplayBins; ++b)
        outAvgDb[static_cast<size_t> (b)] = static_cast<float> (accumDb[static_cast<size_t> (b)] * inv);
}

} // namespace meridia
