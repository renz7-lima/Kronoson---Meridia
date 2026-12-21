#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

MeridiaAudioProcessor::MeridiaAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, &undoManager, "PARAMETERS", meridia::createParameterLayout())
{
    cacheParameterPointers();
    stateA = apvts.copyState();
    stateB = apvts.copyState();
    refCurveDb.fill (-90.0f);
    customUserPresetsFolder = getDefaultUserPresetsFolder();
}

juce::PropertiesFile::Options MeridiaAudioProcessor::makeSettingsOptions() const
{
    juce::PropertiesFile::Options opts;
    opts.applicationName = "Meridia";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    opts.folderName = "KRONOSON/Meridia";
    return opts;
}

bool MeridiaAudioProcessor::isOnboardingDismissed() const
{
    juce::PropertiesFile prefs (makeSettingsOptions());
    return prefs.getBoolValue ("onboardingShown", false);
}

void MeridiaAudioProcessor::setOnboardingDismissed (bool dismissed)
{
    juce::PropertiesFile prefs (makeSettingsOptions());
    prefs.setValue ("onboardingShown", dismissed);
    prefs.saveIfNeeded();
}

void MeridiaAudioProcessor::cacheParameterPointers()
{
    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        auto& bp = bandPtrs[static_cast<size_t> (i)];
        bp.enabled   = apvts.getRawParameterValue (meridia::bandParamId (i, "enabled"));
        bp.bypass    = apvts.getRawParameterValue (meridia::bandParamId (i, "bypass"));
        bp.solo      = apvts.getRawParameterValue (meridia::bandParamId (i, "solo"));
        bp.phase     = apvts.getRawParameterValue (meridia::bandParamId (i, "phase"));
        bp.dyn       = apvts.getRawParameterValue (meridia::bandParamId (i, "dyn"));
        bp.extSC     = apvts.getRawParameterValue (meridia::bandParamId (i, "extSC"));
        bp.softClip  = apvts.getRawParameterValue (meridia::bandParamId (i, "softClip"));
        bp.gainMatch = apvts.getRawParameterValue (meridia::bandParamId (i, "gainMatch"));
        bp.freq      = apvts.getRawParameterValue (meridia::bandParamId (i, "freq"));
        bp.gain      = apvts.getRawParameterValue (meridia::bandParamId (i, "gain"));
        bp.q         = apvts.getRawParameterValue (meridia::bandParamId (i, "q"));
        bp.type      = apvts.getRawParameterValue (meridia::bandParamId (i, "type"));
        bp.slope     = apvts.getRawParameterValue (meridia::bandParamId (i, "slope"));
        bp.ch        = apvts.getRawParameterValue (meridia::bandParamId (i, "ch"));
        bp.thresh    = apvts.getRawParameterValue (meridia::bandParamId (i, "thresh"));
        bp.range     = apvts.getRawParameterValue (meridia::bandParamId (i, "range"));
        bp.att       = apvts.getRawParameterValue (meridia::bandParamId (i, "att"));
        bp.rel       = apvts.getRawParameterValue (meridia::bandParamId (i, "rel"));
    }

    pOutput           = apvts.getRawParameterValue ("output");
    pMix              = apvts.getRawParameterValue ("mix");
    pAutoGain         = apvts.getRawParameterValue ("autoGain");
    pGlobalPhase      = apvts.getRawParameterValue ("globalPhase");
    pBypass           = apvts.getRawParameterValue ("bypass");
    pOversampling     = apvts.getRawParameterValue ("oversampling");
    pLinearPhase      = apvts.getRawParameterValue ("linearPhase");
    pDeltaListen      = apvts.getRawParameterValue ("deltaListen");
    pAnalyzerMode     = apvts.getRawParameterValue ("analyzerMode");
    pAnalyzerFreeze   = apvts.getRawParameterValue ("analyzerFreeze");
    pAnalyzerRes      = apvts.getRawParameterValue ("analyzerRes");
    pAutoBypassOn     = apvts.getRawParameterValue ("autoBypassOn");
    pAutoBypassThresh = apvts.getRawParameterValue ("autoBypassThresh");
    pAutoBypassHoldMs = apvts.getRawParameterValue ("autoBypassHoldMs");
}

void MeridiaAudioProcessor::applyLatency (int osMode, bool linPhase)
{
    int osLat = 0;
    int osFactor = 1;
    if (osMode == 2 && os4x)
    {
        osLat = static_cast<int> (std::lround (os4x->getLatencyInSamples()));
        osFactor = 4;
    }
    else if (osMode == 1 && os2x)
    {
        osLat = static_cast<int> (std::lround (os2x->getLatencyInSamples()));
        osFactor = 2;
    }

    const int lpLat = linPhase ? (meridia::DynamicEQEngine::getLinearPhaseLatencySamples() / osFactor) : 0;
    setLatencySamples (osLat + lpLat);
}

void MeridiaAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostSampleRate = std::max (8000.0, sampleRate);
    const int safeBlock = std::max (1, samplesPerBlock);
    const size_t blockSize = static_cast<size_t> (safeBlock);

    doubleBuffer.setSize (2, safeBlock, false, true, true);
    dryBuffer.setSize (2, safeBlock, false, true, true);
    scDoubleBuffer.setSize (2, safeBlock, false, true, true);

    os2x = std::make_unique<juce::dsp::Oversampling<double>> (
        2, 1, juce::dsp::Oversampling<double>::filterHalfBandPolyphaseIIR, true, false);
    os4x = std::make_unique<juce::dsp::Oversampling<double>> (
        2, 2, juce::dsp::Oversampling<double>::filterHalfBandPolyphaseIIR, true, false);
    os2x->initProcessing (blockSize);
    os4x->initProcessing (blockSize);

    const int osMode = static_cast<int> (std::lround (pOversampling->load (std::memory_order_relaxed)));
    const bool linPhase = pLinearPhase->load (std::memory_order_relaxed) >= 0.5f;
    lastOversamplingMode = osMode;
    lastLinearPhase = linPhase;
    const double osFactor = (osMode == 2) ? 4.0 : (osMode == 1) ? 2.0 : 1.0;

    eqEngine.prepare (hostSampleRate * osFactor);
    eqEngine.setLinearPhaseEnabled (linPhase);
    applyLatency (osMode, linPhase);

    preAnalyzer.setSampleRate (hostSampleRate);
    postAnalyzer.setSampleRate (hostSampleRate);
    midAnalyzer.setSampleRate (hostSampleRate);
    sideAnalyzer.setSampleRate (hostSampleRate);

    outputGainSmooth.reset (hostSampleRate, 0.02);
    mixSmooth.reset (hostSampleRate, 0.02);
    bypassSmooth.reset (hostSampleRate, 0.015);

    outputGainSmooth.setCurrentAndTargetValue (std::pow (10.0, static_cast<double> (pOutput->load()) / 20.0));
    mixSmooth.setCurrentAndTargetValue (static_cast<double> (pMix->load()) * 0.01);
    bypassSmooth.setCurrentAndTargetValue (pBypass->load() >= 0.5f ? 0.0 : 1.0);

    kPreInL = kPreInR = kPreOutL = kPreOutR = 0.0;
    rmsIn = rmsOut = 0.0;
    autoGainSmooth = 1.0;
    silenceCounterSamples = 0;
    autoBypassActive.store (false, std::memory_order_relaxed);
}

void MeridiaAudioProcessor::releaseResources()
{
    eqEngine.reset();
    if (os2x) os2x->reset();
    if (os4x) os4x->reset();
    preAnalyzer.reset();
    postAnalyzer.reset();
    midAnalyzer.reset();
    sideAnalyzer.reset();
}

bool MeridiaAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto inSet = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();

    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    if (inSet != outSet && !(inSet == juce::AudioChannelSet::mono() && outSet == juce::AudioChannelSet::stereo()))
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto scSet = layouts.inputBuses[1];
        if (! scSet.isDisabled() && scSet != juce::AudioChannelSet::mono() && scSet != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

void MeridiaAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const auto startTicks = juce::Time::getHighResolutionTicks();

    auto mainBus = getBusBuffer (buffer, true, 0);
    auto outBus  = getBusBuffer (buffer, false, 0);
    const int numSamples = outBus.getNumSamples();
    const int numIn = mainBus.getNumChannels();
    const int numOut = outBus.getNumChannels();

    for (int ch = numIn; ch < numOut; ++ch)
        outBus.clear (ch, 0, numSamples);

    if (numSamples <= 0 || numOut <= 0)
        return;

    // External sidechain bus check (zero-alloc)
    bool hasExtSc = false;
    const float* scInL = nullptr;
    const float* scInR = nullptr;
    if (getBusCount (true) > 1)
    {
        if (auto* scBusObj = getBus (true, 1); scBusObj != nullptr && scBusObj->isEnabled())
        {
            auto scBuf = getBusBuffer (buffer, true, 1);
            if (scBuf.getNumChannels() > 0 && scBuf.getNumSamples() == numSamples)
            {
                scInL = scBuf.getReadPointer (0);
                scInR = (scBuf.getNumChannels() > 1) ? scBuf.getReadPointer (1) : scInL;
                hasExtSc = true;
            }
        }
    }
    extScConnected.store (hasExtSc, std::memory_order_relaxed);

    // Phase 3: Configurable Auto-Bypass on silence to save CPU
    const float* inL = mainBus.getReadPointer (0);
    const float* inR = (numIn > 1) ? mainBus.getReadPointer (1) : inL;

    float blockPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        blockPeak = std::max (blockPeak, std::max (std::abs (inL[i]), std::abs (inR[i])));

    if (hasExtSc && scInL != nullptr && scInR != nullptr)
    {
        for (int i = 0; i < numSamples; ++i)
            blockPeak = std::max (blockPeak, std::max (std::abs (scInL[i]), std::abs (scInR[i])));
    }

    const bool autoBypassEnabled = pAutoBypassOn->load (std::memory_order_relaxed) >= 0.5f;
    if (autoBypassEnabled)
    {
        const float threshLin = std::pow (10.0f, pAutoBypassThresh->load (std::memory_order_relaxed) / 20.0f);
        const int holdSamples = static_cast<int> (hostSampleRate * (pAutoBypassHoldMs->load (std::memory_order_relaxed) * 0.001));
        if (blockPeak < threshLin)
        {
            silenceCounterSamples = std::min (holdSamples + numSamples, silenceCounterSamples + numSamples);
            if (silenceCounterSamples >= holdSamples)
            {
                autoBypassActive.store (true, std::memory_order_relaxed);
                inputPeakDb.store (-90.0f, std::memory_order_relaxed);
                outputPeakDb.store (-90.0f, std::memory_order_relaxed);
                cpuPercent.store (0.0f, std::memory_order_relaxed);
                return;
            }
        }
        else
        {
            silenceCounterSamples = 0;
            autoBypassActive.store (false, std::memory_order_relaxed);
        }
    }
    else
    {
        silenceCounterSamples = 0;
        autoBypassActive.store (false, std::memory_order_relaxed);
    }

    // Sync oversampling, linear-phase FIR & PDC latency
    const int osMode = static_cast<int> (std::lround (pOversampling->load (std::memory_order_relaxed)));
    const bool linPhase = pLinearPhase->load (std::memory_order_relaxed) >= 0.5f;
    if (osMode != lastOversamplingMode || linPhase != lastLinearPhase)
    {
        lastOversamplingMode = osMode;
        lastLinearPhase = linPhase;
        const double factor = (osMode == 2) ? 4.0 : (osMode == 1) ? 2.0 : 1.0;
        eqEngine.prepare (hostSampleRate * factor);
        eqEngine.setLinearPhaseEnabled (linPhase);
        if (os2x) os2x->reset();
        if (os4x) os4x->reset();
        applyLatency (osMode, linPhase);
    }

    // Sync analyzer resolution & freeze flags
    const int resMode = static_cast<int> (std::lround (pAnalyzerRes->load (std::memory_order_relaxed)));
    const bool frozen = pAnalyzerFreeze->load (std::memory_order_relaxed) >= 0.5f;
    for (auto* a : { &preAnalyzer, &postAnalyzer, &midAnalyzer, &sideAnalyzer })
    {
        a->setResolution (resMode);
        a->setFrozen (frozen);
    }

    // Sync all 8 band runtime parameters
    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        const auto& bp = bandPtrs[static_cast<size_t> (i)];
        meridia::BandRuntimeParams rp;
        rp.enabled      = bp.enabled->load (std::memory_order_relaxed) >= 0.5f;
        rp.bypass       = bp.bypass->load (std::memory_order_relaxed) >= 0.5f;
        rp.solo         = bp.solo->load (std::memory_order_relaxed) >= 0.5f;
        rp.phaseInvert  = bp.phase->load (std::memory_order_relaxed) >= 0.5f;
        rp.dynamicOn    = bp.dyn->load (std::memory_order_relaxed) >= 0.5f;
        rp.extSidechain = bp.extSC->load (std::memory_order_relaxed) >= 0.5f;
        rp.softClip     = bp.softClip->load (std::memory_order_relaxed) >= 0.5f;
        rp.gainMatch    = bp.gainMatch->load (std::memory_order_relaxed) >= 0.5f;
        rp.freqHz       = bp.freq->load (std::memory_order_relaxed);
        rp.gainDb       = bp.gain->load (std::memory_order_relaxed);
        rp.q            = bp.q->load (std::memory_order_relaxed);
        rp.type         = static_cast<int> (std::lround (bp.type->load (std::memory_order_relaxed)));
        rp.slope        = static_cast<int> (std::lround (bp.slope->load (std::memory_order_relaxed)));
        rp.channel      = static_cast<int> (std::lround (bp.ch->load (std::memory_order_relaxed)));
        rp.thresholdDb  = bp.thresh->load (std::memory_order_relaxed);
        rp.rangeDb      = bp.range->load (std::memory_order_relaxed);
        rp.attackMs     = bp.att->load (std::memory_order_relaxed);
        rp.releaseMs    = bp.rel->load (std::memory_order_relaxed);
        eqEngine.setBandParams (i, rp);
    }

    eqEngine.setGlobalPhaseInvert (pGlobalPhase->load (std::memory_order_relaxed) >= 0.5f);

    if (doubleBuffer.getNumSamples() < numSamples)
    {
        doubleBuffer.setSize (2, numSamples, false, false, true);
        dryBuffer.setSize (2, numSamples, false, false, true);
        scDoubleBuffer.setSize (2, numSamples, false, false, true);
    }

    double* dL = doubleBuffer.getWritePointer (0);
    double* dR = doubleBuffer.getWritePointer (1);
    double* dryL = dryBuffer.getWritePointer (0);
    double* dryR = dryBuffer.getWritePointer (1);
    double* scDL = scDoubleBuffer.getWritePointer (0);
    double* scDR = scDoubleBuffer.getWritePointer (1);

    float peakIn = 0.0f;
    const bool analyzerPre = (static_cast<int> (std::lround (pAnalyzerMode->load (std::memory_order_relaxed))) == 1);

    for (int i = 0; i < numSamples; ++i)
    {
        const double l = static_cast<double> (inL[i]);
        const double r = static_cast<double> (inR[i]);
        dL[i] = dryL[i] = l;
        dR[i] = dryR[i] = r;
        scDL[i] = hasExtSc ? static_cast<double> (scInL[i]) : 0.0;
        scDR[i] = hasExtSc ? static_cast<double> (scInR[i]) : 0.0;

        preAnalyzer.pushSample (static_cast<float> (0.5 * (l + r)));
        if (analyzerPre)
        {
            midAnalyzer.pushSample (static_cast<float> (0.5 * (l + r)));
            sideAnalyzer.pushSample (static_cast<float> (0.5 * (l - r)));
        }
        peakIn = std::max (peakIn, static_cast<float> (std::max (std::abs (l), std::abs (r))));
    }

    const int osFactor = (osMode == 2) ? 4 : (osMode == 1) ? 2 : 1;
    auto runEqBlock = [this, scDL, scDR, hasExtSc, osFactor, numSamples] (juce::dsp::AudioBlock<double>& blk)
    {
        double* chL = blk.getChannelPointer (0);
        double* chR = blk.getChannelPointer (1);
        const size_t n = blk.getNumSamples();
        for (size_t i = 0; i < n; ++i)
        {
            const size_t scIdx = std::min (static_cast<size_t> (numSamples - 1), i / static_cast<size_t> (osFactor));
            eqEngine.processStereoSample (chL[i], chR[i], scDL[scIdx], scDR[scIdx], hasExtSc);
        }
    };

    juce::dsp::AudioBlock<double> baseBlock (
        doubleBuffer.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));

    if (osMode == 2 && os4x)
    {
        auto osBlk = os4x->processSamplesUp (baseBlock);
        runEqBlock (osBlk);
        os4x->processSamplesDown (baseBlock);
    }
    else if (osMode == 1 && os2x)
    {
        auto osBlk = os2x->processSamplesUp (baseBlock);
        runEqBlock (osBlk);
        os2x->processSamplesDown (baseBlock);
    }
    else
    {
        runEqBlock (baseBlock);
    }

    const bool autoGainOn = pAutoGain->load (std::memory_order_relaxed) >= 0.5f;
    const bool deltaOn = pDeltaListen->load (std::memory_order_relaxed) >= 0.5f;

    outputGainSmooth.setTargetValue (std::pow (10.0, static_cast<double> (pOutput->load (std::memory_order_relaxed)) / 20.0));
    mixSmooth.setTargetValue (std::clamp (static_cast<double> (pMix->load (std::memory_order_relaxed)) * 0.01, 0.0, 1.0));
    bypassSmooth.setTargetValue (pBypass->load (std::memory_order_relaxed) >= 0.5f ? 0.0 : 1.0);

    float* outL = outBus.getWritePointer (0);
    float* outR = (numOut > 1) ? outBus.getWritePointer (1) : nullptr;
    float peakOut = 0.0f;
    const double rmsAlpha = 0.0005;

    for (int i = 0; i < numSamples; ++i)
    {
        const double dl = dryL[i];
        const double dr = dryR[i];
        const double wl = dL[i];
        const double wr = dR[i];

        const double inHL = dl - 0.85 * kPreInL;   kPreInL = dl;
        const double inHR = dr - 0.85 * kPreInR;   kPreInR = dr;
        const double outHL = wl - 0.85 * kPreOutL; kPreOutL = wl;
        const double outHR = wr - 0.85 * kPreOutR; kPreOutR = wr;

        rmsIn  += rmsAlpha * (0.5 * (inHL * inHL + inHR * inHR) - rmsIn);
        rmsOut += rmsAlpha * (0.5 * (outHL * outHL + outHR * outHR) - rmsOut);

        double targetAuto = 1.0;
        if (autoGainOn && rmsIn > 1.0e-6 && rmsOut > 1.0e-6)
            targetAuto = std::clamp (std::sqrt (rmsIn / rmsOut), 0.25, 4.0);
        autoGainSmooth += 0.0008 * (targetAuto - autoGainSmooth);

        const double mix = mixSmooth.getNextValue();
        const double outG = outputGainSmooth.getNextValue();
        const double active = bypassSmooth.getNextValue();

        const double compWetL = wl * autoGainSmooth;
        const double compWetR = wr * autoGainSmooth;

        const double procL = deltaOn ? (compWetL - dl) : (dl + (compWetL - dl) * mix);
        const double procR = deltaOn ? (compWetR - dr) : (dr + (compWetR - dr) * mix);

        const float outFL = static_cast<float> (dl + (procL * outG - dl) * active);
        const float outFR = static_cast<float> (dr + (procR * outG - dr) * active);

        if (outR != nullptr)
        {
            outL[i] = outFL;
            outR[i] = outFR;
        }
        else
        {
            outL[i] = 0.5f * (outFL + outFR);
        }

        const float postMono = 0.5f * (outFL + outFR);
        postAnalyzer.pushSample (postMono);
        if (! analyzerPre)
        {
            midAnalyzer.pushSample (postMono);
            sideAnalyzer.pushSample (0.5f * (outFL - outFR));
        }

        peakOut = std::max (peakOut, std::max (std::abs (outFL), std::abs (outFR)));
    }

    const float inDb  = 20.0f * std::log10 (std::max (1.0e-5f, peakIn));
    const float outDb = 20.0f * std::log10 (std::max (1.0e-5f, peakOut));

    const float prevIn = inputPeakDb.load (std::memory_order_relaxed);
    const float prevOut = outputPeakDb.load (std::memory_order_relaxed);
    inputPeakDb.store  (inDb > prevIn ? inDb : prevIn - 0.8f, std::memory_order_relaxed);
    outputPeakDb.store (outDb > prevOut ? outDb : prevOut - 0.8f, std::memory_order_relaxed);

    const auto elapsedTicks = juce::Time::getHighResolutionTicks() - startTicks;
    const double elapsedSec = juce::Time::highResolutionTicksToSeconds (elapsedTicks);
    const double budgetSec = static_cast<double> (numSamples) / hostSampleRate;
    const float instantCpu = static_cast<float> (std::clamp ((elapsedSec / std::max (1.0e-6, budgetSec)) * 100.0, 0.0, 99.9));
    const float prevCpu = cpuPercent.load (std::memory_order_relaxed);
    cpuPercent.store (prevCpu + 0.12f * (instantCpu - prevCpu), std::memory_order_relaxed);
}

void MeridiaAudioProcessor::setParamPlain (const juce::String& id, float plainVal)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
}

void MeridiaAudioProcessor::restoreStatePreservingWindow (const juce::ValueTree& incoming)
{
    if (! incoming.isValid())
        return;

    const float keepExpanded = apvts.getRawParameterValue ("expandedMode")->load (std::memory_order_relaxed);
    apvts.replaceState (incoming.createCopy());
    setParamPlain ("expandedMode", keepExpanded);
}

// =============================================================================
// 64-step Visual Undo / Redo Curve History
// =============================================================================
void MeridiaAudioProcessor::pushUndoSnapshot()
{
    auto snap = apvts.copyState();
    if (! undoStack.empty() && undoStack.back().isEquivalentTo (snap))
        return;

    undoStack.push_back (std::move (snap));
    if (undoStack.size() > kMaxUndoSteps)
        undoStack.erase (undoStack.begin());
    redoStack.clear();
}

bool MeridiaAudioProcessor::performUndo()
{
    if (undoStack.empty())
        return false;

    redoStack.push_back (apvts.copyState());
    if (redoStack.size() > kMaxUndoSteps)
        redoStack.erase (redoStack.begin());

    auto prev = std::move (undoStack.back());
    undoStack.pop_back();
    restoreStatePreservingWindow (prev);
    return true;
}

bool MeridiaAudioProcessor::performRedo()
{
    if (redoStack.empty())
        return false;

    undoStack.push_back (apvts.copyState());
    if (undoStack.size() > kMaxUndoSteps)
        undoStack.erase (undoStack.begin());

    auto next = std::move (redoStack.back());
    redoStack.pop_back();
    restoreStatePreservingWindow (next);
    return true;
}

// =============================================================================
// Factory Presets & Real A/B State Slots
// =============================================================================
void MeridiaAudioProcessor::setCurrentProgram (int index)
{
    const auto& presets = meridia::getFactoryPresets();
    if (index < 0 || index >= static_cast<int> (presets.size()))
        return;

    pushUndoSnapshot();
    currentProgramIndex = index;
    const auto& preset = presets[static_cast<size_t> (index)];

    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        const auto& b = preset.bands[static_cast<size_t> (i)];
        setParamPlain (meridia::bandParamId (i, "enabled"),   b.enabled ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "bypass"),    b.bypass ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "solo"),      b.solo ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "phase"),     b.phaseInvert ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "dyn"),       b.dynamicOn ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "extSC"),     b.extSidechain ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "softClip"),  b.softClip ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "gainMatch"), b.gainMatch ? 1.0f : 0.0f);
        setParamPlain (meridia::bandParamId (i, "freq"),      b.freqHz);
        setParamPlain (meridia::bandParamId (i, "gain"),      b.gainDb);
        setParamPlain (meridia::bandParamId (i, "q"),         b.q);
        setParamPlain (meridia::bandParamId (i, "type"),      static_cast<float> (b.type));
        setParamPlain (meridia::bandParamId (i, "slope"),     static_cast<float> (b.slope));
        setParamPlain (meridia::bandParamId (i, "ch"),        static_cast<float> (b.channel));
        setParamPlain (meridia::bandParamId (i, "thresh"),    b.thresholdDb);
        setParamPlain (meridia::bandParamId (i, "range"),     b.rangeDb);
        setParamPlain (meridia::bandParamId (i, "att"),       b.attackMs);
        setParamPlain (meridia::bandParamId (i, "rel"),       b.releaseMs);
    }

    setParamPlain ("output", preset.outputDb);
    setParamPlain ("mix", preset.mixPct);
    setParamPlain ("autoGain", preset.autoGain ? 1.0f : 0.0f);
    setParamPlain ("globalPhase", preset.globalPhase ? 1.0f : 0.0f);
}

const juce::String MeridiaAudioProcessor::getProgramName (int index)
{
    const auto& presets = meridia::getFactoryPresets();
    if (index >= 0 && index < static_cast<int> (presets.size()))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void MeridiaAudioProcessor::setABSlot (bool useB)
{
    if (useB == usingSlotB)
        return;

    if (usingSlotB) stateB = apvts.copyState();
    else            stateA = apvts.copyState();

    usingSlotB = useB;
    auto& target = usingSlotB ? stateB : stateA;
    restoreStatePreservingWindow (target);
}

void MeridiaAudioProcessor::copyActiveToOtherAB()
{
    if (usingSlotB) stateA = apvts.copyState();
    else            stateB = apvts.copyState();
}

// =============================================================================
// .keq (JSON) Independent EQ Curve Export / Import
// =============================================================================
bool MeridiaAudioProcessor::exportCurveToKeq (const juce::File& file) const
{
    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty ("format", "kronoson_meridia_keq");
    root->setProperty ("version", 3);
    root->setProperty ("output", apvts.getRawParameterValue ("output")->load());
    root->setProperty ("mix", apvts.getRawParameterValue ("mix")->load());
    root->setProperty ("autoGain", apvts.getRawParameterValue ("autoGain")->load() >= 0.5f);
    root->setProperty ("globalPhase", apvts.getRawParameterValue ("globalPhase")->load() >= 0.5f);
    root->setProperty ("linearPhase", apvts.getRawParameterValue ("linearPhase")->load() >= 0.5f);

    juce::Array<juce::var> bandsArr;
    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        auto bObj = std::make_unique<juce::DynamicObject>();
        auto get = [this, i] (const juce::String& s) { return apvts.getRawParameterValue (meridia::bandParamId (i, s))->load(); };
        bObj->setProperty ("enabled",   get ("enabled") >= 0.5f);
        bObj->setProperty ("bypass",    get ("bypass") >= 0.5f);
        bObj->setProperty ("solo",      get ("solo") >= 0.5f);
        bObj->setProperty ("phase",     get ("phase") >= 0.5f);
        bObj->setProperty ("dyn",       get ("dyn") >= 0.5f);
        bObj->setProperty ("extSC",     get ("extSC") >= 0.5f);
        bObj->setProperty ("softClip",  get ("softClip") >= 0.5f);
        bObj->setProperty ("gainMatch", get ("gainMatch") >= 0.5f);
        bObj->setProperty ("freq",      get ("freq"));
        bObj->setProperty ("gain",      get ("gain"));
        bObj->setProperty ("q",         get ("q"));
        bObj->setProperty ("type",      static_cast<int> (std::lround (get ("type"))));
        bObj->setProperty ("slope",     static_cast<int> (std::lround (get ("slope"))));
        bObj->setProperty ("ch",        static_cast<int> (std::lround (get ("ch"))));
        bObj->setProperty ("thresh",    get ("thresh"));
        bObj->setProperty ("range",     get ("range"));
        bObj->setProperty ("att",       get ("att"));
        bObj->setProperty ("rel",       get ("rel"));
        bandsArr.add (juce::var (bObj.release()));
    }
    root->setProperty ("bands", bandsArr);

    const auto jsonText = juce::JSON::toString (juce::var (root.release()), false);
    return file.replaceWithText (jsonText);
}

bool MeridiaAudioProcessor::importCurveFromKeq (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    const auto parsed = juce::JSON::parse (file);
    auto* root = parsed.getDynamicObject();
    if (root == nullptr)
        return false;

    if (root->getProperty ("format").toString() != "kronoson_meridia_keq")
        return false;

    pushUndoSnapshot();

    if (root->hasProperty ("output"))      setParamPlain ("output", static_cast<float> (root->getProperty ("output")));
    if (root->hasProperty ("mix"))         setParamPlain ("mix", static_cast<float> (root->getProperty ("mix")));
    if (root->hasProperty ("autoGain"))    setParamPlain ("autoGain", static_cast<bool> (root->getProperty ("autoGain")) ? 1.0f : 0.0f);
    if (root->hasProperty ("globalPhase")) setParamPlain ("globalPhase", static_cast<bool> (root->getProperty ("globalPhase")) ? 1.0f : 0.0f);
    if (root->hasProperty ("linearPhase")) setParamPlain ("linearPhase", static_cast<bool> (root->getProperty ("linearPhase")) ? 1.0f : 0.0f);

    if (auto* arr = root->getProperty ("bands").getArray())
    {
        const int count = std::min (arr->size(), meridia::kMaxBands);
        for (int i = 0; i < count; ++i)
        {
            if (auto* b = (*arr)[i].getDynamicObject())
            {
                auto setB = [this, i, b] (const char* key)
                {
                    if (b->hasProperty (key))
                        setParamPlain (meridia::bandParamId (i, key), static_cast<bool> (b->getProperty (key)) ? 1.0f : 0.0f);
                };
                auto setF = [this, i, b] (const char* key)
                {
                    if (b->hasProperty (key))
                        setParamPlain (meridia::bandParamId (i, key), static_cast<float> (b->getProperty (key)));
                };
                setB ("enabled"); setB ("bypass"); setB ("solo"); setB ("phase");
                setB ("dyn"); setB ("extSC"); setB ("softClip"); setB ("gainMatch");
                setF ("freq"); setF ("gain"); setF ("q");
                setF ("type"); setF ("slope"); setF ("ch");
                setF ("thresh"); setF ("range"); setF ("att"); setF ("rel");
            }
        }
    }
    return true;
}

// =============================================================================
// EQ Matching (Reusing SpectrumAnalyzer FFT — zero duplicate FFT code)
// =============================================================================
void MeridiaAudioProcessor::captureCurrentAsReference()
{
    preAnalyzer.copySpectrumDb (refCurveDb);
    refCurveValid = true;
    refCurveLabel = "Live Capture";
}

bool MeridiaAudioProcessor::loadReferenceAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr)
        return false;

    const int maxSamples = static_cast<int> (std::min<juce::int64> (reader->lengthInSamples, static_cast<juce::int64> (reader->sampleRate * 30.0)));
    if (maxSamples < 64)
        return false;

    juce::AudioBuffer<float> refBuf (static_cast<int> (std::min<unsigned int> (2u, reader->numChannels)), maxSamples);
    reader->read (&refBuf, 0, maxSamples, 0, true, reader->numChannels > 1);

    preAnalyzer.computeSpectrumFromBuffer (refBuf, reader->sampleRate, refCurveDb);
    refCurveValid = true;
    refCurveLabel = file.getFileNameWithoutExtension();
    return true;
}

bool MeridiaAudioProcessor::exportReferenceCurve (const juce::File& file) const
{
    if (! refCurveValid)
        return false;

    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty ("format", "kronoson_meridia_kref");
    root->setProperty ("label", refCurveLabel);

    juce::Array<juce::var> pts;
    for (float db : refCurveDb)
        pts.add (db);
    root->setProperty ("binsDb", pts);

    return file.replaceWithText (juce::JSON::toString (juce::var (root.release()), false));
}

bool MeridiaAudioProcessor::importReferenceCurve (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    const auto parsed = juce::JSON::parse (file);
    auto* root = parsed.getDynamicObject();
    if (root == nullptr || root->getProperty ("format").toString() != "kronoson_meridia_kref")
        return false;

    auto* pts = root->getProperty ("binsDb").getArray();
    if (pts == nullptr || pts->size() != meridia::SpectrumAnalyzer::kDisplayBins)
        return false;

    for (int i = 0; i < meridia::SpectrumAnalyzer::kDisplayBins; ++i)
        refCurveDb[static_cast<size_t> (i)] = static_cast<float> ((*pts)[i]);
    refCurveValid = true;
    refCurveLabel = root->getProperty ("label").toString();
    return true;
}

bool MeridiaAudioProcessor::applyEqMatch (float intensity01)
{
    if (! refCurveValid)
        return false;

    std::array<float, meridia::SpectrumAnalyzer::kDisplayBins> curDb {};
    preAnalyzer.copySpectrumDb (curDb);

    // Compute mean levels to remove overall loudness offset before matching tonal balance
    double sumRef = 0.0, sumCur = 0.0;
    int validCount = 0;
    for (size_t i = 16; i < meridia::SpectrumAnalyzer::kDisplayBins - 12; ++i)
    {
        sumRef += refCurveDb[i];
        sumCur += curDb[i];
        ++validCount;
    }
    const float offsetDb = (validCount > 0) ? static_cast<float> ((sumRef - sumCur) / static_cast<double> (validCount)) : 0.0f;

    pushUndoSnapshot();

    // 8 log-spaced target centers covering 45 Hz .. 14 kHz
    static const std::array<float, meridia::kMaxBands> centers = {
        63.0f, 140.0f, 300.0f, 650.0f, 1400.0f, 3000.0f, 6400.0f, 12500.0f
    };
    const float kMinF = 20.0f, kMaxF = 20000.0f;
    const float scale = std::clamp (intensity01, 0.0f, 1.0f);

    for (int b = 0; b < meridia::kMaxBands; ++b)
    {
        const float f = centers[static_cast<size_t> (b)];
        const float norm = (std::log10 (f) - std::log10 (kMinF)) / (std::log10 (kMaxF) - std::log10 (kMinF));
        const int centerBin = std::clamp (static_cast<int> (std::lround (norm * (meridia::SpectrumAnalyzer::kDisplayBins - 1))), 4, meridia::SpectrumAnalyzer::kDisplayBins - 5);

        float diffAccum = 0.0f;
        for (int k = -4; k <= 4; ++k)
        {
            const size_t idx = static_cast<size_t> (centerBin + k);
            diffAccum += (refCurveDb[idx] - curDb[idx] - offsetDb);
        }
        const float avgDiff = std::clamp ((diffAccum / 9.0f) * scale, -12.0f, 12.0f);

        setParamPlain (meridia::bandParamId (b, "enabled"), 1.0f);
        setParamPlain (meridia::bandParamId (b, "bypass"),  0.0f);
        setParamPlain (meridia::bandParamId (b, "dyn"),     0.0f);
        setParamPlain (meridia::bandParamId (b, "freq"),    f);
        setParamPlain (meridia::bandParamId (b, "gain"),    avgDiff);
        setParamPlain (meridia::bandParamId (b, "q"),       (b == 0 || b == 7) ? 0.72f : 1.15f);
        setParamPlain (meridia::bandParamId (b, "type"),    static_cast<float> (b == 0 ? meridia::FilterType::LowShelf
                                                                              : b == 7 ? meridia::FilterType::HighShelf
                                                                                       : meridia::FilterType::Bell));
    }
    return true;
}

void MeridiaAudioProcessor::clearReferenceCurve()
{
    refCurveValid = false;
    refCurveLabel.clear();
    refCurveDb.fill (-90.0f);
}

// =============================================================================
// User Presets (Local Folders)
// =============================================================================
juce::File MeridiaAudioProcessor::getDefaultUserPresetsFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("KRONOSON").getChildFile ("Meridia").getChildFile ("Presets");
}

juce::File MeridiaAudioProcessor::getUserPresetsFolder() const
{
    return customUserPresetsFolder.getFullPathName().isNotEmpty()
        ? customUserPresetsFolder
        : getDefaultUserPresetsFolder();
}

void MeridiaAudioProcessor::setUserPresetsFolder (const juce::File& folder)
{
    if (folder.isDirectory())
        customUserPresetsFolder = folder;
}

bool MeridiaAudioProcessor::saveUserPreset (const juce::String& name)
{
    const auto dir = getUserPresetsFolder();
    if (! dir.exists())
        dir.createDirectory();

    const auto safeName = juce::File::createLegalFileName (name.trim().isEmpty() ? "User Preset" : name.trim());
    const auto target = dir.getChildFile (safeName + ".keq");
    return exportCurveToKeq (target);
}

bool MeridiaAudioProcessor::loadUserPresetFile (const juce::File& file)
{
    return importCurveFromKeq (file);
}

juce::Array<juce::File> MeridiaAudioProcessor::listUserPresetFiles() const
{
    juce::Array<juce::File> found;
    const auto dir = getUserPresetsFolder();
    if (dir.isDirectory())
        dir.findChildFiles (found, juce::File::findFiles, true, "*.keq");
    found.sort();
    return found;
}

// =============================================================================
// DAW State Persistence (main state + A/B slots)
// =============================================================================
void MeridiaAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (usingSlotB) stateB = apvts.copyState();
    else            stateA = apvts.copyState();

    juce::ValueTree wrapper ("MERIDIA_STATE");
    wrapper.setProperty ("usingSlotB", usingSlotB, nullptr);
    wrapper.addChild (apvts.copyState(), -1, nullptr);

    if (stateA.isValid())
    {
        juce::ValueTree wrapA ("SLOT_A");
        wrapA.addChild (stateA.createCopy(), -1, nullptr);
        wrapper.addChild (wrapA, -1, nullptr);
    }
    if (stateB.isValid())
    {
        juce::ValueTree wrapB ("SLOT_B");
        wrapB.addChild (stateB.createCopy(), -1, nullptr);
        wrapper.addChild (wrapB, -1, nullptr);
    }

    if (auto xml = wrapper.createXml())
        copyXmlToBinary (*xml, destData);
}

void MeridiaAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        if (tree.hasType ("MERIDIA_STATE"))
        {
            usingSlotB = static_cast<bool> (tree.getProperty ("usingSlotB", false));
            auto main = tree.getChildWithName (apvts.state.getType());
            if (main.isValid())
                apvts.replaceState (main.createCopy());

            if (auto wA = tree.getChildWithName ("SLOT_A"); wA.isValid() && wA.getNumChildren() > 0)
                stateA = wA.getChild (0).createCopy();
            if (auto wB = tree.getChildWithName ("SLOT_B"); wB.isValid() && wB.getNumChildren() > 0)
                stateB = wB.getChild (0).createCopy();
        }
        else if (tree.hasType (apvts.state.getType()))
        {
            // Backwards compatibility with Phase 1 & Phase 2 sessions
            apvts.replaceState (tree);
            stateA = tree.createCopy();
            stateB = tree.createCopy();
        }
    }
}

juce::AudioProcessorEditor* MeridiaAudioProcessor::createEditor()
{
    return new MeridiaAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MeridiaAudioProcessor();
}
