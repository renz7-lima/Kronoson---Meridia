#include "DynamicEQ.h"
#include <juce_core/juce_core.h>
#include <algorithm>

namespace meridia
{

namespace
{
constexpr double kTwoPi = juce::MathConstants<double>::twoPi;

Biquad64 makeOnePoleLP (double sr, double freqHz) noexcept
{
    Biquad64 c;
    const double f = std::clamp (freqHz, 18.0, sr * 0.45);
    const double x = std::exp (-kTwoPi * f / sr);
    c.b0 = 1.0 - x;
    c.a1 = -x;
    return c;
}

Biquad64 makeOnePoleHP (double sr, double freqHz) noexcept
{
    Biquad64 c;
    const double f = std::clamp (freqHz, 18.0, sr * 0.45);
    const double x = std::exp (-kTwoPi * f / sr);
    c.b0 = 0.5 * (1.0 + x);
    c.b1 = -0.5 * (1.0 + x);
    c.a1 = -x;
    return c;
}
} // namespace

// =============================================================================
// LinearPhaseConvolver (FIR overlap-add mastering mode, exact 1024-sample PDC)
// =============================================================================
LinearPhaseConvolver::LinearPhaseConvolver() : fft (kFftOrder)
{
    firSpectrum.fill ({ 1.0f, 0.0f });
    reset();
}

void LinearPhaseConvolver::prepare (double sr) noexcept
{
    sampleRate = std::max (8000.0, sr);
    reset();
}

void LinearPhaseConvolver::reset() noexcept
{
    inBufL.fill (0.0f);
    inBufR.fill (0.0f);
    olaL.fill (0.0f);
    olaR.fill (0.0f);
    outBufL.fill (0.0f);
    outBufR.fill (0.0f);
    hopPos = 0;
}

void LinearPhaseConvolver::processHop() noexcept
{
    auto convolveChannel = [this] (const std::array<float, kHop>& in,
                                   std::array<float, kFftSize>& ola,
                                   std::array<float, kHop>& out) noexcept
    {
        sigTime.fill ({ 0.0f, 0.0f });
        for (int i = 0; i < kHop; ++i)
            sigTime[static_cast<size_t> (i)] = std::complex<float> (in[static_cast<size_t> (i)], 0.0f);

        fft.perform (sigTime.data(), sigFreq.data(), false);
        for (int k = 0; k < kFftSize; ++k)
            sigFreq[static_cast<size_t> (k)] *= firSpectrum[static_cast<size_t> (k)];
        fft.perform (sigFreq.data(), sigTime.data(), true);

        for (int i = 0; i < kFftSize; ++i)
            ola[static_cast<size_t> (i)] += sigTime[static_cast<size_t> (i)].real();

        for (int i = 0; i < kHop; ++i)
            out[static_cast<size_t> (i)] = ola[static_cast<size_t> (i)];

        for (int i = 0; i < kFftSize - kHop; ++i)
            ola[static_cast<size_t> (i)] = ola[static_cast<size_t> (i + kHop)];
        for (int i = kFftSize - kHop; i < kFftSize; ++i)
            ola[static_cast<size_t> (i)] = 0.0f;
    };

    convolveChannel (inBufL, olaL, outBufL);
    convolveChannel (inBufR, olaR, outBufR);
}

void LinearPhaseConvolver::processStereoSample (double& left, double& right) noexcept
{
    const size_t idx = static_cast<size_t> (hopPos);
    const float oL = outBufL[idx];
    const float oR = outBufR[idx];

    inBufL[idx] = static_cast<float> (left);
    inBufR[idx] = static_cast<float> (right);

    left = static_cast<double> (oL);
    right = static_cast<double> (oR);

    if (++hopPos >= kHop)
    {
        hopPos = 0;
        processHop();
    }
}

// =============================================================================
// Biquad64
// =============================================================================
Biquad64 Biquad64::makeFilter (FilterType type, double sampleRate, double freqHz,
                               double gainDb, double q, bool firstOrderOnly) noexcept
{
    const double sr = std::max (8000.0, sampleRate);
    const double f = std::clamp (freqHz, 18.0, sr * 0.45);
    const double safeQ = std::clamp (q, 0.1, 18.0);

    if (firstOrderOnly)
    {
        if (type == FilterType::LowPass)  return makeOnePoleLP (sr, f);
        if (type == FilterType::HighPass) return makeOnePoleHP (sr, f);
    }

    const double w0 = kTwoPi * f / sr;
    const double cosW0 = std::cos (w0);
    const double sinW0 = std::sin (w0);
    const double alpha = sinW0 / (2.0 * safeQ);
    const double A = std::pow (10.0, std::clamp (gainDb, -36.0, 36.0) / 40.0);

    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a0 = 1.0, a1 = 0.0, a2 = 0.0;

    switch (type)
    {
        case FilterType::LowShelf:
        {
            const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * (sinW0 / (2.0 * std::clamp (safeQ, 0.2, 4.0)));
            b0 =        A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha);
            b1 =  2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0);
            b2 =        A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha);
            a0 =             (A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha;
            a1 = -2.0 *     ((A - 1.0) + (A + 1.0) * cosW0);
            a2 =             (A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha;
            break;
        }

        case FilterType::HighShelf:
        case FilterType::Tilt:
        {
            const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * (sinW0 / (2.0 * std::clamp (safeQ, 0.2, 4.0)));
            b0 =        A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha);
            b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
            b2 =        A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha);
            a0 =             (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
            a1 =  2.0 *     ((A - 1.0) - (A + 1.0) * cosW0);
            a2 =             (A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha;
            break;
        }

        case FilterType::Bell:
            b0 = 1.0 + alpha * A;
            b1 = -2.0 * cosW0;
            b2 = 1.0 - alpha * A;
            a0 = 1.0 + alpha / A;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha / A;
            break;

        case FilterType::Notch:
            b0 = 1.0;
            b1 = -2.0 * cosW0;
            b2 = 1.0;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;

        case FilterType::LowPass:
            b0 = (1.0 - cosW0) * 0.5;
            b1 =  1.0 - cosW0;
            b2 = (1.0 - cosW0) * 0.5;
            a0 =  1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 =  1.0 - alpha;
            break;

        case FilterType::HighPass:
            b0 =  (1.0 + cosW0) * 0.5;
            b1 = -(1.0 + cosW0);
            b2 =  (1.0 + cosW0) * 0.5;
            a0 =   1.0 + alpha;
            a1 =  -2.0 * cosW0;
            a2 =   1.0 - alpha;
            break;

        case FilterType::AllPass:
            b0 =  1.0 - alpha;
            b1 = -2.0 * cosW0;
            b2 =  1.0 + alpha;
            a0 =  1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 =  1.0 - alpha;
            break;
    }

    Biquad64 out;
    const double invA0 = (std::abs (a0) > 1.0e-12) ? (1.0 / a0) : 1.0;
    out.b0 = b0 * invA0;
    out.b1 = b1 * invA0;
    out.b2 = b2 * invA0;
    out.a1 = a1 * invA0;
    out.a2 = a2 * invA0;
    return out;
}

Biquad64 Biquad64::makeBandPass (double sampleRate, double freqHz, double q) noexcept
{
    const double sr = std::max (8000.0, sampleRate);
    const double f = std::clamp (freqHz, 20.0, sr * 0.45);
    const double safeQ = std::clamp (q, 0.35, 12.0);

    const double w0 = kTwoPi * f / sr;
    const double cosW0 = std::cos (w0);
    const double sinW0 = std::sin (w0);
    const double alpha = sinW0 / (2.0 * safeQ);
    const double invA0 = 1.0 / (1.0 + alpha);

    Biquad64 out;
    out.b0 = alpha * invA0;
    out.b1 = 0.0;
    out.b2 = -alpha * invA0;
    out.a1 = (-2.0 * cosW0) * invA0;
    out.a2 = (1.0 - alpha) * invA0;
    return out;
}

inline double DynamicBand::applySoftClip (double x) noexcept
{
    const double ax = std::abs (x);
    if (ax <= 0.85)
        return x;
    const double sign = (x < 0.0) ? -1.0 : 1.0;
    return sign * (0.85 + 0.15 * std::tanh ((ax - 0.85) * 4.5));
}

void DynamicBand::prepare (double sr) noexcept
{
    sampleRate = std::max (8000.0, sr);
    reset();
    recomputeSidechain();
    recomputeFilters (static_cast<double> (params.gainDb));
}

void DynamicBand::reset() noexcept
{
    for (auto& s : filterL) s.reset();
    for (auto& s : filterR) s.reset();
    scFilterL.reset();
    scFilterR.reset();
    soloFilterL.reset();
    soloFilterR.reset();
    envelope = 0.0;
    bandRmsIn = 0.0;
    bandRmsOut = 0.0;
    bandGainMatch = 1.0;
    dynamicDeltaDb.store (0.0f, std::memory_order_relaxed);
}

void DynamicBand::updateParams (const BandRuntimeParams& p) noexcept
{
    const bool shapeChanged = (std::abs (p.freqHz - params.freqHz) > 0.05f)
                           || (std::abs (p.q - params.q) > 0.002f)
                           || (p.type != params.type)
                           || (p.slope != params.slope);
    const bool gainChanged = std::abs (p.gainDb - params.gainDb) > 0.01f;
    const bool envChanged = (std::abs (p.attackMs - params.attackMs) > 0.05f)
                         || (std::abs (p.releaseMs - params.releaseMs) > 0.05f);

    params = p;

    if (envChanged)
    {
        const double attSec = std::clamp (static_cast<double> (params.attackMs) * 0.001, 0.0005, 0.5);
        const double relSec = std::clamp (static_cast<double> (params.releaseMs) * 0.001, 0.005, 2.0);
        attackCoeff = 1.0 - std::exp (-1.0 / (sampleRate * attSec));
        releaseCoeff = 1.0 - std::exp (-1.0 / (sampleRate * relSec));
    }

    if (shapeChanged)
        recomputeSidechain();

    if (shapeChanged || gainChanged)
    {
        const double delta = params.dynamicOn ? static_cast<double> (dynamicDeltaDb.load (std::memory_order_relaxed)) : 0.0;
        recomputeFilters (static_cast<double> (params.gainDb) + delta);
    }

    if (! params.dynamicOn || ! isActive())
        dynamicDeltaDb.store (0.0f, std::memory_order_relaxed);
}

void DynamicBand::recomputeSidechain() noexcept
{
    const double detQ = std::clamp (static_cast<double> (params.q) * 1.15, 0.6, 8.0);
    scFilterL = Biquad64::makeBandPass (sampleRate, static_cast<double> (params.freqHz), detQ);
    scFilterR = scFilterL;
    scFilterL.reset();
    scFilterR.reset();

    soloFilterL = Biquad64::makeBandPass (sampleRate, static_cast<double> (params.freqHz), std::clamp (static_cast<double> (params.q), 0.7, 10.0));
    soloFilterR = soloFilterL;
}

void DynamicBand::recomputeFilters (double effectiveGainDb) noexcept
{
    const auto fType = static_cast<FilterType> (params.type);
    const auto slope = static_cast<SlopeMode> (params.slope);

    auto assignStage = [this] (int stageIdx, const Biquad64& c) noexcept
    {
        const size_t idx = static_cast<size_t> (stageIdx);
        filterL[idx].b0 = c.b0; filterL[idx].b1 = c.b1; filterL[idx].b2 = c.b2;
        filterL[idx].a1 = c.a1; filterL[idx].a2 = c.a2;
        filterR[idx].b0 = c.b0; filterR[idx].b1 = c.b1; filterR[idx].b2 = c.b2;
        filterR[idx].a1 = c.a1; filterR[idx].a2 = c.a2;
        displayFilter[idx] = c;
    };

    if (fType == FilterType::Tilt)
    {
        activeStages = 2;
        const auto lowC  = Biquad64::makeFilter (FilterType::LowShelf,  sampleRate, static_cast<double> (params.freqHz), -effectiveGainDb * 0.5, static_cast<double> (params.q), false);
        const auto highC = Biquad64::makeFilter (FilterType::HighShelf, sampleRate, static_cast<double> (params.freqHz),  effectiveGainDb * 0.5, static_cast<double> (params.q), false);
        assignStage (0, lowC);
        assignStage (1, highC);
    }
    else
    {
        const bool isCut = (fType == FilterType::LowPass || fType == FilterType::HighPass);
        const bool isFirstOrder = isCut && (slope == SlopeMode::dB6);

        int stages = 1;
        if (isCut)
        {
            if (slope == SlopeMode::dB24)      stages = 2;
            else if (slope == SlopeMode::dB48) stages = 4;
        }
        activeStages = stages;

        const double stageGain = (isCut || fType == FilterType::AllPass) ? 0.0 : effectiveGainDb;
        const double baseQ = (isCut && stages > 1) ? 0.7071067811865475 : static_cast<double> (params.q);
        const auto coeffs = Biquad64::makeFilter (fType, sampleRate, static_cast<double> (params.freqHz),
                                                  stageGain, baseQ, isFirstOrder);
        for (int s = 0; s < kMaxStages; ++s)
            assignStage (s, coeffs);
    }

    lastAppliedGainDb = effectiveGainDb;
}

void DynamicBand::processStereoSample (double& left, double& right,
                                       double extScL, double extScR, bool hasExtSc) noexcept
{
    if (! isActive())
        return;

    const auto route = static_cast<ChannelRoute> (params.channel);

    double procA = left;
    double procB = right;
    bool useBoth = true;
    bool isMS = false;
    bool isLeftOnly = false;
    bool isRightOnly = false;

    switch (route)
    {
        case ChannelRoute::Mid:
            procA = 0.5 * (left + right);
            procB = 0.5 * (left - right);
            isMS = true;
            useBoth = false;
            break;

        case ChannelRoute::Side:
            procA = 0.5 * (left - right);
            procB = 0.5 * (left + right);
            isMS = true;
            useBoth = false;
            break;

        case ChannelRoute::Left:
            procA = left;
            isLeftOnly = true;
            useBoth = false;
            break;

        case ChannelRoute::Right:
            procA = right;
            isRightOnly = true;
            useBoth = false;
            break;

        case ChannelRoute::Stereo:
        default:
            break;
    }

    if (params.dynamicOn)
    {
        const bool useExternal = params.extSidechain && hasExtSc;
        const double detInL = useExternal ? extScL : procA;
        const double detInR = useExternal ? extScR : (useBoth ? procB : procA);

        const double scL = scFilterL.process (detInL);
        const double scR = scFilterR.process (detInR);
        const double det = std::max (std::abs (scL), std::abs (scR));

        const double coeff = (det > envelope) ? attackCoeff : releaseCoeff;
        envelope += coeff * (det - envelope);

        if ((++coeffUpdateCounter & 15) == 0)
        {
            const double envDb = 20.0 * std::log10 (std::max (1.0e-7, envelope));
            const double overDb = std::max (0.0, envDb - static_cast<double> (params.thresholdDb));
            const double ratio = std::clamp (overDb / 18.0, 0.0, 1.0);
            const double deltaDb = ratio * static_cast<double> (params.rangeDb);

            dynamicDeltaDb.store (static_cast<float> (deltaDb), std::memory_order_relaxed);
            const double targetGain = static_cast<double> (params.gainDb) + deltaDb;
            if (std::abs (targetGain - lastAppliedGainDb) > 0.03)
                recomputeFilters (targetGain);
        }
    }

    const double dryA = procA;
    const double dryB = procB;

    for (int s = 0; s < activeStages; ++s)
    {
        const size_t idx = static_cast<size_t> (s);
        procA = filterL[idx].process (procA);
        if (useBoth)
            procB = filterR[idx].process (procB);
    }

    if (params.gainMatch)
    {
        const double alpha = 0.0012;
        const double inSq = useBoth ? 0.5 * (dryA * dryA + dryB * dryB) : (dryA * dryA);
        const double outSq = useBoth ? 0.5 * (procA * procA + procB * procB) : (procA * procA);
        bandRmsIn += alpha * (inSq - bandRmsIn);
        bandRmsOut += alpha * (outSq - bandRmsOut);

        double target = 1.0;
        if (bandRmsIn > 1.0e-6 && bandRmsOut > 1.0e-6)
            target = std::clamp (std::sqrt (bandRmsIn / bandRmsOut), 0.25, 4.0);
        bandGainMatch += 0.0015 * (target - bandGainMatch);
        procA *= bandGainMatch;
        if (useBoth)
            procB *= bandGainMatch;
    }

    if (params.dynamicOn && params.softClip)
    {
        procA = applySoftClip (procA);
        if (useBoth)
            procB = applySoftClip (procB);
    }

    if (params.phaseInvert)
    {
        procA = dryA - (procA - dryA);
        if (useBoth)
            procB = dryB - (procB - dryB);
    }

    if (isMS)
    {
        if (route == ChannelRoute::Mid)
        {
            left = procA + procB;
            right = procA - procB;
        }
        else
        {
            left = procB + procA;
            right = procB - procA;
        }
    }
    else if (isLeftOnly)
        left = procA;
    else if (isRightOnly)
        right = procA;
    else
    {
        left = procA;
        right = procB;
    }
}

void DynamicBand::processSoloAudition (double& left, double& right) noexcept
{
    left = soloFilterL.process (left) * 1.4;
    right = soloFilterR.process (right) * 1.4;
}

double DynamicBand::getResponseMagnitudeDb (double freqHz, bool includeDynamicDelta) const noexcept
{
    if (! isActive())
        return 0.0;

    const auto fType = static_cast<FilterType> (params.type);
    if (fType == FilterType::AllPass)
        return 0.0;

    const double omega = kTwoPi * std::clamp (freqHz, 18.0, sampleRate * 0.48) / sampleRate;
    double mag = 1.0;

    if (includeDynamicDelta || fType == FilterType::Tilt)
    {
        for (int s = 0; s < activeStages; ++s)
            mag *= displayFilter[static_cast<size_t> (s)].magnitudeAt (omega);
    }
    else
    {
        const auto slope = static_cast<SlopeMode> (params.slope);
        const bool isCut = (fType == FilterType::LowPass || fType == FilterType::HighPass);
        const bool firstOrder = isCut && (slope == SlopeMode::dB6);
        const double baseQ = (isCut && activeStages > 1) ? 0.7071067811865475 : static_cast<double> (params.q);
        const auto staticCoeff = Biquad64::makeFilter (fType, sampleRate, static_cast<double> (params.freqHz),
                                                       isCut ? 0.0 : static_cast<double> (params.gainDb),
                                                       baseQ, firstOrder);
        for (int s = 0; s < activeStages; ++s)
            mag *= staticCoeff.magnitudeAt (omega);
    }

    return std::clamp (20.0 * std::log10 (std::max (1.0e-5, mag)), -36.0, 36.0);
}

// =============================================================================
// DynamicEQEngine
// =============================================================================
void DynamicEQEngine::prepare (double sr) noexcept
{
    sampleRate = std::max (8000.0, sr);
    for (auto& b : bands)
        b.prepare (sampleRate);
    linearConvolver.prepare (sampleRate);
    firDirty = true;
    firRebuildCooldown = 0;
}

void DynamicEQEngine::reset() noexcept
{
    for (auto& b : bands)
        b.reset();
    linearConvolver.reset();
    firDirty = true;
}

void DynamicEQEngine::setLinearPhaseEnabled (bool enabled) noexcept
{
    if (linearPhaseOn != enabled)
    {
        linearPhaseOn = enabled;
        linearConvolver.reset();
        firDirty = true;
    }
}

void DynamicEQEngine::setBandParams (int index, const BandRuntimeParams& p) noexcept
{
    if (index < 0 || index >= kMaxBands)
        return;

    const auto& prev = bands[static_cast<size_t> (index)].getParams();
    if (prev.enabled != p.enabled || prev.bypass != p.bypass || prev.type != p.type
        || prev.slope != p.slope || std::abs (prev.freqHz - p.freqHz) > 0.25f
        || std::abs (prev.gainDb - p.gainDb) > 0.03f || std::abs (prev.q - p.q) > 0.005f)
    {
        firDirty = true;
    }
    bands[static_cast<size_t> (index)].updateParams (p);
}

void DynamicEQEngine::rebuildLinearPhaseIfNeeded() noexcept
{
    if (! linearPhaseOn || ! firDirty)
        return;

    if (firRebuildCooldown > 0)
    {
        --firRebuildCooldown;
        return;
    }

    linearConvolver.rebuildKernel ([this] (double freqHz) noexcept
    {
        return getCompositeMagnitudeDb (freqHz, false);
    });
    firDirty = false;
    firRebuildCooldown = 256; // throttle rebuilds during fast knob drags
}

bool DynamicEQEngine::hasAnySolo() const noexcept
{
    for (const auto& b : bands)
        if (b.isSolo())
            return true;
    return false;
}

void DynamicEQEngine::processStereoSample (double& left, double& right,
                                           double extScL, double extScR, bool hasExtSc) noexcept
{
    if (hasAnySolo())
    {
        double sumL = 0.0;
        double sumR = 0.0;
        for (auto& b : bands)
        {
            if (b.isSolo())
            {
                double tL = left;
                double tR = right;
                b.processSoloAudition (tL, tR);
                sumL += tL;
                sumR += tR;
            }
        }
        left = sumL;
        right = sumR;
    }
    else if (linearPhaseOn)
    {
        rebuildLinearPhaseIfNeeded();
        linearConvolver.processStereoSample (left, right);
    }
    else
    {
        for (auto& b : bands)
            b.processStereoSample (left, right, extScL, extScR, hasExtSc);
    }

    if (globalPhaseInvert)
    {
        left = -left;
        right = -right;
    }
}

float DynamicEQEngine::getBandDynamicDeltaDb (int index) const noexcept
{
    if (index >= 0 && index < kMaxBands)
        return bands[static_cast<size_t> (index)].getDynamicDeltaDb();
    return 0.0f;
}

double DynamicEQEngine::getBandMagnitudeDb (int index, double freqHz, bool includeDynamic) const noexcept
{
    if (index >= 0 && index < kMaxBands)
        return bands[static_cast<size_t> (index)].getResponseMagnitudeDb (freqHz, includeDynamic);
    return 0.0;
}

double DynamicEQEngine::getCompositeMagnitudeDb (double freqHz, bool includeDynamic) const noexcept
{
    double totalDb = 0.0;
    for (const auto& b : bands)
        totalDb += b.getResponseMagnitudeDb (freqHz, includeDynamic);
    return std::clamp (totalDb, -36.0, 36.0);
}

} // namespace meridia
