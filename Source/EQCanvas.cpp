#include "EQCanvas.h"
#include "LookAndFeel.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float kMinFreq = 20.0f;
constexpr float kMaxFreq = 20000.0f;
constexpr float kNodeRadius = 11.5f;
} // namespace

EQCanvas::EQCanvas (MeridiaAudioProcessor& processor) : audioProcessor (processor)
{
    setRepaintsOnMouseActivity (true);
    setTooltip ("Arrastra nodo: Freq/Gain | Rueda: Q | Ctrl+Rueda: Zoom | Espacio o botón medio: Pan | Doble clic: Bypass | Clic derecho: Menú | Clic vacío: Nueva banda");
    startTimerHz (30);
}

void EQCanvas::setSelectedBand (int index)
{
    selectedBand = juce::jlimit (0, meridia::kMaxBands - 1, index);
    repaint();
}

void EQCanvas::setSpacePanActive (bool active)
{
    spaceHeld = active;
    if (! panning)
        setMouseCursor (spaceHeld ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void EQCanvas::resetZoomAndPan()
{
    zoomFactor = 1.0f;
    viewCenterLog = 0.5f;
    dbRangeHalf = 24.0f;
    clampPan();
    repaint();
}

void EQCanvas::clampPan()
{
    const float halfSpan = 0.5f / std::max (1.0f, zoomFactor);
    viewCenterLog = std::clamp (viewCenterLog, halfSpan, 1.0f - halfSpan);
}

float EQCanvas::getVisibleMinFreq() const noexcept
{
    const float halfSpan = 0.5f / std::max (1.0f, zoomFactor);
    const float t0 = std::clamp (viewCenterLog - halfSpan, 0.0f, 1.0f);
    return kMinFreq * std::pow (kMaxFreq / kMinFreq, t0);
}

float EQCanvas::getVisibleMaxFreq() const noexcept
{
    const float halfSpan = 0.5f / std::max (1.0f, zoomFactor);
    const float t1 = std::clamp (viewCenterLog + halfSpan, 0.0f, 1.0f);
    return kMinFreq * std::pow (kMaxFreq / kMinFreq, t1);
}

void EQCanvas::timerCallback()
{
    // Optimize repaint when auto-bypassed and not interacting
    if (audioProcessor.isAutoBypassed() && draggingBand < 0 && ! panning)
        return;

    const int mode = static_cast<int> (std::lround (audioProcessor.apvts.getRawParameterValue ("analyzerMode")->load()));
    const bool msOverlay = audioProcessor.apvts.getRawParameterValue ("analyzerMS")->load() >= 0.5f;

    if (mode == 1) audioProcessor.getPreAnalyzer().updateSpectrum();
    else           audioProcessor.getPostAnalyzer().updateSpectrum();

    if (msOverlay)
    {
        audioProcessor.getMidAnalyzer().updateSpectrum();
        audioProcessor.getSideAnalyzer().updateSpectrum();
    }
    repaint();
}

juce::Rectangle<float> EQCanvas::getPlotArea() const noexcept
{
    return getLocalBounds().toFloat().withTrimmedLeft (38.0f).withTrimmedRight (18.0f)
                                     .withTrimmedTop (18.0f).withTrimmedBottom (26.0f);
}

float EQCanvas::freqToX (float freqHz) const noexcept
{
    const auto plot = getPlotArea();
    const float logTotal = std::log10 (kMaxFreq / kMinFreq);
    const float normFull = (std::log10 (std::clamp (freqHz, kMinFreq, kMaxFreq)) - std::log10 (kMinFreq)) / logTotal;

    const float halfSpan = 0.5f / std::max (1.0f, zoomFactor);
    const float t0 = viewCenterLog - halfSpan;
    const float tSpan = halfSpan * 2.0f;
    const float viewNorm = (normFull - t0) / std::max (1.0e-5f, tSpan);
    return plot.getX() + viewNorm * plot.getWidth();
}

float EQCanvas::xToFreq (float x) const noexcept
{
    const auto plot = getPlotArea();
    const float viewNorm = std::clamp ((x - plot.getX()) / std::max (1.0f, plot.getWidth()), 0.0f, 1.0f);
    const float halfSpan = 0.5f / std::max (1.0f, zoomFactor);
    const float t0 = viewCenterLog - halfSpan;
    const float normFull = std::clamp (t0 + viewNorm * (halfSpan * 2.0f), 0.0f, 1.0f);
    return kMinFreq * std::pow (kMaxFreq / kMinFreq, normFull);
}

float EQCanvas::dbToY (float db) const noexcept
{
    const auto plot = getPlotArea();
    const float norm = (std::clamp (db, -dbRangeHalf, dbRangeHalf) + dbRangeHalf) / (dbRangeHalf * 2.0f);
    return plot.getBottom() - norm * plot.getHeight();
}

float EQCanvas::yToDb (float y) const noexcept
{
    const auto plot = getPlotArea();
    const float norm = std::clamp ((plot.getBottom() - y) / std::max (1.0f, plot.getHeight()), 0.0f, 1.0f);
    return -dbRangeHalf + norm * (dbRangeHalf * 2.0f);
}

float EQCanvas::getBandParam (int bandIndex, const juce::String& suffix) const
{
    return audioProcessor.apvts.getRawParameterValue (meridia::bandParamId (bandIndex, suffix))->load();
}

void EQCanvas::setBandParam (int bandIndex, const juce::String& suffix, float plainValue)
{
    if (auto* p = audioProcessor.apvts.getParameter (meridia::bandParamId (bandIndex, suffix)))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

int EQCanvas::hitTestNode (juce::Point<float> pos) const noexcept
{
    const auto plot = getPlotArea().expanded (14.0f);
    if (! plot.contains (pos))
        return -1;

    for (int i = meridia::kMaxBands - 1; i >= 0; --i)
    {
        if (getBandParam (i, "enabled") < 0.5f)
            continue;
        const float nx = freqToX (getBandParam (i, "freq"));
        const float ny = dbToY (getBandParam (i, "gain"));
        if (pos.getDistanceFrom ({ nx, ny }) <= kNodeRadius + 7.0f)
            return i;
    }
    return -1;
}

void EQCanvas::drawSpectrumFill (juce::Graphics& g, juce::Rectangle<float> plot,
                                 meridia::SpectrumAnalyzer& analyzer,
                                 juce::Colour fillCol, juce::Colour strokeCol,
                                 bool drawStroke) const
{
    juce::Path fillPath;
    juce::Path strokePath;
    const int steps = 180;
    const float logMin = std::log10 (kMinFreq);
    const float logSpan = std::log10 (kMaxFreq / kMinFreq);

    fillPath.startNewSubPath (plot.getX(), plot.getBottom());
    for (int i = 0; i <= steps; ++i)
    {
        const float viewT = static_cast<float> (i) / static_cast<float> (steps);
        const float x = plot.getX() + viewT * plot.getWidth();
        const float hz = xToFreq (x);
        const float normFull = std::clamp ((std::log10 (hz) - logMin) / logSpan, 0.0f, 1.0f);
        const float db = analyzer.getMagnitudeDbAtNormalizedX (normFull);
        const float norm = std::clamp ((db + 80.0f) / 80.0f, 0.0f, 1.0f);
        const float y = plot.getBottom() - norm * (plot.getHeight() * 0.92f);

        fillPath.lineTo (x, y);
        if (i == 0) strokePath.startNewSubPath (x, y);
        else        strokePath.lineTo (x, y);
    }
    fillPath.lineTo (plot.getRight(), plot.getBottom());
    fillPath.closeSubPath();

    g.setColour (fillCol);
    g.fillPath (fillPath);

    if (drawStroke)
    {
        g.setColour (strokeCol);
        g.strokePath (strokePath, juce::PathStrokeType (1.25f));
    }
}

void EQCanvas::drawReferenceCurve (juce::Graphics& g, juce::Rectangle<float> plot) const
{
    if (! audioProcessor.hasReferenceCurve())
        return;

    const auto& ref = audioProcessor.getReferenceCurveDb();
    const float logMin = std::log10 (kMinFreq);
    const float logSpan = std::log10 (kMaxFreq / kMinFreq);
    const int steps = 180;

    juce::Path refPath;
    for (int i = 0; i <= steps; ++i)
    {
        const float viewT = static_cast<float> (i) / static_cast<float> (steps);
        const float x = plot.getX() + viewT * plot.getWidth();
        const float hz = xToFreq (x);
        const float normFull = std::clamp ((std::log10 (hz) - logMin) / logSpan, 0.0f, 1.0f);
        const float fPos = normFull * static_cast<float> (meridia::SpectrumAnalyzer::kDisplayBins - 1);
        const int i0 = static_cast<int> (std::floor (fPos));
        const int i1 = std::min (i0 + 1, meridia::SpectrumAnalyzer::kDisplayBins - 1);
        const float frac = fPos - static_cast<float> (i0);
        const float db = ref[static_cast<size_t> (i0)] * (1.0f - frac) + ref[static_cast<size_t> (i1)] * frac;

        const float norm = std::clamp ((db + 80.0f) / 80.0f, 0.0f, 1.0f);
        const float y = plot.getBottom() - norm * (plot.getHeight() * 0.92f);
        if (i == 0) refPath.startNewSubPath (x, y);
        else        refPath.lineTo (x, y);
    }

    juce::Path dashed;
    const float dashLengths[2] = { 5.0f, 4.0f };
    juce::PathStrokeType (1.4f).createDashedStroke (dashed, refPath, dashLengths, 2);
    g.setColour (meridia::Colours::cream.withAlpha (0.55f));
    g.fillPath (dashed);
}

void EQCanvas::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    meridia::drawFloatingCard (g, bounds, 10.0f, expandedCardShadow);

    const auto plot = getPlotArea();

    // Horizontal dB gridlines (respects vertical zoom range)
    const float stepDb = (dbRangeHalf <= 12.0f) ? 6.0f : 12.0f;
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    for (float db = -dbRangeHalf; db <= dbRangeHalf + 0.01f; db += stepDb)
    {
        const float y = dbToY (db);
        g.setColour (std::abs (db) < 0.01f ? meridia::Colours::border.brighter (0.18f) : meridia::Colours::gridLine);
        g.drawHorizontalLine (static_cast<int> (std::lround (y)), plot.getX(), plot.getRight());
        const juce::String lbl = (db > 0.0f ? "+" : "") + juce::String (static_cast<int> (std::lround (db)));
        g.setColour (meridia::Colours::textFaint);
        g.drawText (lbl, juce::Rectangle<float> (4.0f, y - 7.0f, 28.0f, 14.0f), juce::Justification::right);
    }

    // Vertical log frequency gridlines (dynamic culling when zoomed/panned)
    static const std::array<float, 19> freqTicks = {
        20.0f, 30.0f, 50.0f, 70.0f, 100.0f, 150.0f, 200.0f, 300.0f, 500.0f, 700.0f,
        1000.0f, 1500.0f, 2000.0f, 3000.0f, 5000.0f, 7000.0f, 10000.0f, 15000.0f, 20000.0f
    };
    float lastLabelX = -100.0f;
    for (float f : freqTicks)
    {
        const float x = freqToX (f);
        if (x < plot.getX() - 1.0f || x > plot.getRight() + 1.0f)
            continue;
        g.setColour (meridia::Colours::gridLine);
        g.drawVerticalLine (static_cast<int> (std::lround (x)), plot.getY(), plot.getBottom());
        if (x - lastLabelX >= 36.0f)
        {
            const juce::String fl = (f >= 1000.0f)
                ? ((std::fmod (f, 1000.0f) < 1.0f) ? juce::String (static_cast<int> (f / 1000.0f)) + "k"
                                                   : juce::String (f / 1000.0f, 1) + "k")
                : juce::String (static_cast<int> (f));
            g.setColour (meridia::Colours::textFaint);
            g.drawText (fl, juce::Rectangle<float> (x - 18.0f, plot.getBottom() + 6.0f, 36.0f, 14.0f),
                        juce::Justification::centred);
            lastLabelX = x;
        }
    }

    const bool frozen    = audioProcessor.apvts.getRawParameterValue ("analyzerFreeze")->load() >= 0.5f;
    const bool msOverlay = audioProcessor.apvts.getRawParameterValue ("analyzerMS")->load() >= 0.5f;
    const bool noteSnap  = audioProcessor.apvts.getRawParameterValue ("noteSnap")->load() >= 0.5f;
    const bool deltaOn   = audioProcessor.apvts.getRawParameterValue ("deltaListen")->load() >= 0.5f;
    const bool linPhase  = audioProcessor.apvts.getRawParameterValue ("linearPhase")->load() >= 0.5f;

    {
        juce::Graphics::ScopedSaveState clipState (g);
        g.reduceClipRegion (plot.toNearestInt());

        // 1) Spectrum FFT fill
        if (msOverlay)
        {
            drawSpectrumFill (g, plot, audioProcessor.getMidAnalyzer(),
                              meridia::Colours::amber.withAlpha (0.14f),
                              meridia::Colours::amber.withAlpha (0.45f), true);
            drawSpectrumFill (g, plot, audioProcessor.getSideAnalyzer(),
                              meridia::Colours::mint.withAlpha (0.12f),
                              meridia::Colours::mint.withAlpha (0.45f), true);
        }
        else
        {
            const int mode = static_cast<int> (std::lround (audioProcessor.apvts.getRawParameterValue ("analyzerMode")->load()));
            auto& analyzer = (mode == 1) ? audioProcessor.getPreAnalyzer() : audioProcessor.getPostAnalyzer();
            drawSpectrumFill (g, plot, analyzer,
                              juce::Colour (0xff272b32).withAlpha (0.68f),
                              juce::Colours::transparentBlack, false);
        }

        // 1b) EQ Match reference spectrum overlay (dashed cream)
        drawReferenceCurve (g, plot);

        // 2) Composite EQ curve
        const auto& engine = audioProcessor.getEqEngine();
        const float zeroY = dbToY (0.0f);
        const int curveSteps = 260;

        juce::Path eqLine;
        juce::Path eqFill;
        for (int i = 0; i <= curveSteps; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (curveSteps);
            const float x = plot.getX() + t * plot.getWidth();
            const float hz = xToFreq (x);
            const float db = static_cast<float> (engine.getCompositeMagnitudeDb (static_cast<double> (hz), ! linPhase));
            const float y = dbToY (db);
            if (i == 0)
            {
                eqLine.startNewSubPath (x, y);
                eqFill.startNewSubPath (x, zeroY);
                eqFill.lineTo (x, y);
            }
            else
            {
                eqLine.lineTo (x, y);
                eqFill.lineTo (x, y);
            }
        }
        eqFill.lineTo (plot.getRight(), zeroY);
        eqFill.closeSubPath();

        const bool bypassed = audioProcessor.apvts.getRawParameterValue ("bypass")->load() >= 0.5f;
        const auto curveCol = bypassed ? meridia::Colours::textFaint
                            : deltaOn  ? meridia::Colours::mint
                                       : meridia::Colours::amber;
        g.setColour (curveCol.withAlpha (bypassed ? 0.05f : 0.14f));
        g.fillPath (eqFill);
        g.setColour (curveCol);
        g.strokePath (eqLine, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 3) Selected node vertical dashed guideline
        if (getBandParam (selectedBand, "enabled") >= 0.5f)
        {
            const float sx = freqToX (getBandParam (selectedBand, "freq"));
            const float sy = dbToY (getBandParam (selectedBand, "gain"));
            const float dash[2] = { 4.0f, 4.0f };
            g.setColour (meridia::getBandColour (selectedBand).withAlpha (0.55f));
            g.drawDashedLine (juce::Line<float> (sx, sy + kNodeRadius, sx, plot.getBottom()), dash, 2, 1.0f);
        }

        // 4) Nodes + dynamic delta + badges
        for (int i = 0; i < meridia::kMaxBands; ++i)
        {
            if (getBandParam (i, "enabled") < 0.5f)
                continue;

            const float freq = getBandParam (i, "freq");
            const float gain = getBandParam (i, "gain");
            const bool bandBypass = getBandParam (i, "bypass") >= 0.5f;
            const bool bandSolo = getBandParam (i, "solo") >= 0.5f;
            const bool bandDyn = getBandParam (i, "dyn") >= 0.5f;
            const bool bandExt = getBandParam (i, "extSC") >= 0.5f;
            const int ch = static_cast<int> (std::lround (getBandParam (i, "ch")));

            const float nx = freqToX (freq);
            const float ny = dbToY (gain);
            const auto col = bandBypass ? meridia::Colours::textFaint : meridia::getBandColour (i);

            if (bandDyn && ! bandBypass && ! linPhase)
            {
                const float delta = engine.getBandDynamicDeltaDb (i);
                const float dynY = dbToY (gain + delta);
                if (std::abs (delta) > 0.1f)
                {
                    g.setColour (meridia::Colours::mint.withAlpha (0.85f));
                    g.drawLine (nx, ny, nx, dynY, 2.0f);
                    g.fillEllipse (nx - 3.0f, dynY - 3.0f, 6.0f, 6.0f);
                }
            }

            if (i == selectedBand || i == hoveredBand)
            {
                const float haloR = kNodeRadius + 9.0f;
                g.setColour (meridia::Colours::cream.withAlpha (i == selectedBand ? 0.14f : 0.08f));
                g.fillEllipse (nx - haloR, ny - haloR, haloR * 2.0f, haloR * 2.0f);
                g.setColour (meridia::Colours::cream.withAlpha (i == selectedBand ? 0.55f : 0.25f));
                g.drawEllipse (nx - haloR, ny - haloR, haloR * 2.0f, haloR * 2.0f, 1.0f);
            }

            g.setColour (col);
            g.fillEllipse (nx - kNodeRadius, ny - kNodeRadius, kNodeRadius * 2.0f, kNodeRadius * 2.0f);
            g.setColour (meridia::Colours::bg);
            g.drawEllipse (nx - kNodeRadius, ny - kNodeRadius, kNodeRadius * 2.0f, kNodeRadius * 2.0f, 1.8f);

            g.setColour (meridia::Colours::darkInk);
            g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
            g.drawText (juce::String (i + 1),
                        juce::Rectangle<float> (nx - kNodeRadius, ny - kNodeRadius, kNodeRadius * 2.0f, kNodeRadius * 2.0f),
                        juce::Justification::centred);

            juce::String badge;
            if (ch == 1) badge += "M";
            else if (ch == 2) badge += "S";
            else if (ch == 3) badge += "L";
            else if (ch == 4) badge += "R";
            if (bandDyn) badge += (badge.isEmpty() ? (bandExt ? "EXT" : "D") : (bandExt ? "·EXT" : "·D"));
            if (bandSolo) badge += (badge.isEmpty() ? "SOLO" : "·SOLO");

            if (badge.isNotEmpty() && i != selectedBand)
            {
                g.setColour (meridia::Colours::cream.withAlpha (0.85f));
                g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
                g.drawText (badge, juce::Rectangle<float> (nx - 26.0f, ny + kNodeRadius + 2.0f, 52.0f, 11.0f),
                            juce::Justification::centred);
            }
        }
    }

    // Status corner legend (only active states — zero fake telemetry)
    juce::String status;
    if (zoomFactor > 1.02f)               status += juce::String (zoomFactor, 1) + "×";
    if (std::abs (dbRangeHalf - 24.0f) > 0.5f) status += (status.isEmpty() ? "" : " · ") + juce::String ("±") + juce::String (static_cast<int> (dbRangeHalf)) + " dB";
    if (linPhase)                          status += (status.isEmpty() ? "LIN-PHASE" : " · LIN-PHASE");
    if (frozen)                            status += (status.isEmpty() ? "FROZEN" : " · FROZEN");
    if (msOverlay)                         status += (status.isEmpty() ? "M/S" : " · M/S");
    if (deltaOn)                           status += (status.isEmpty() ? "DELTA" : " · DELTA");
    if (audioProcessor.hasReferenceCurve()) status += (status.isEmpty() ? "REF" : " · REF");

    if (status.isNotEmpty())
    {
        g.setColour (linPhase || deltaOn ? meridia::Colours::mint : meridia::Colours::textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (status, juce::Rectangle<float> (plot.getRight() - 300.0f, plot.getY() + 2.0f, 294.0f, 14.0f),
                    juce::Justification::right);
    }

    // 5) Floating pill readout above selected node
    if (getBandParam (selectedBand, "enabled") >= 0.5f)
    {
        const float freq = getBandParam (selectedBand, "freq");
        const float gain = getBandParam (selectedBand, "gain");
        const float q    = getBandParam (selectedBand, "q");

        juce::String tipText = "Band " + juce::String (selectedBand + 1)
            + " · " + meridia::formatFrequency (freq);
        if (noteSnap)
            tipText += " (" + meridia::getNearestNoteName (freq) + ")";
        tipText += " · " + meridia::formatDb (gain) + " · Q " + juce::String (q, 1);

        const float pillW = noteSnap ? 248.0f : 212.0f;
        const float pillH = 26.0f;
        const float nx = freqToX (freq);
        const float ny = dbToY (gain);
        const float px = std::clamp (nx - pillW * 0.5f, plot.getX() + 4.0f, plot.getRight() - pillW - 4.0f);
        float py = ny - kNodeRadius - pillH - 14.0f;
        if (py < plot.getY() + 4.0f)
            py = ny + kNodeRadius + 14.0f;

        const juce::Rectangle<float> pill (px, py, pillW, pillH);
        g.setColour (meridia::Colours::bg.withAlpha (0.94f));
        g.fillRoundedRectangle (pill, 6.0f);
        g.setColour (meridia::Colours::border);
        g.drawRoundedRectangle (pill, 6.0f, 1.0f);

        g.setColour (meridia::Colours::cream);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (tipText, pill, juce::Justification::centred);
    }
}

void EQCanvas::mouseDown (const juce::MouseEvent& e)
{
    // Space + drag or Middle button => Pan graph
    if ((spaceHeld && e.mods.isLeftButtonDown()) || e.mods.isMiddleButtonDown())
    {
        panning = true;
        panStartMouseX = e.position.x;
        panStartCenter = viewCenterLog;
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        return;
    }

    const int hit = hitTestNode (e.position);

    if (e.mods.isRightButtonDown() && hit >= 0)
    {
        selectedBand = hit;
        if (onBandSelected) onBandSelected (selectedBand);
        showNodeContextMenu (hit);
        return;
    }

    // Ctrl + Click node => reset band gain to 0 dB
    if (hit >= 0 && e.mods.isCtrlDown() && e.mods.isLeftButtonDown())
    {
        if (onBeforeCurveEdit) onBeforeCurveEdit();
        setBandParam (hit, "gain", 0.0f);
        selectedBand = hit;
        if (onBandSelected) onBandSelected (selectedBand);
        repaint();
        return;
    }

    if (hit >= 0)
    {
        selectedBand = hit;
        draggingBand = hit;
        dragUndoCommitted = false;
        if (onBandSelected) onBandSelected (selectedBand);
        repaint();
        return;
    }

    if (e.mods.isLeftButtonDown() && getPlotArea().contains (e.position))
    {
        if (onBeforeCurveEdit) onBeforeCurveEdit();
        enableNextBandAt (e.position);
    }
}

void EQCanvas::mouseDrag (const juce::MouseEvent& e)
{
    if (panning)
    {
        const auto plot = getPlotArea();
        const float dxNorm = (e.position.x - panStartMouseX) / std::max (1.0f, plot.getWidth());
        const float span = 1.0f / std::max (1.0f, zoomFactor);
        viewCenterLog = panStartCenter - dxNorm * span;
        clampPan();
        repaint();
        return;
    }

    if (draggingBand < 0)
        return;

    if (! dragUndoCommitted)
    {
        if (onBeforeCurveEdit) onBeforeCurveEdit();
        dragUndoCommitted = true;
    }

    float freq = xToFreq (e.position.x);
    if (audioProcessor.apvts.getRawParameterValue ("noteSnap")->load() >= 0.5f)
        freq = meridia::snapFrequencyToMusicalOrStd (freq);

    setBandParam (draggingBand, "freq", freq);
    setBandParam (draggingBand, "gain", yToDb (e.position.y));
    repaint();
}

void EQCanvas::mouseUp (const juce::MouseEvent&)
{
    panning = false;
    draggingBand = -1;
    dragUndoCommitted = false;
    setMouseCursor (spaceHeld ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void EQCanvas::mouseMove (const juce::MouseEvent& e)
{
    if (spaceHeld)
        return;

    const int hit = hitTestNode (e.position);
    if (hit != hoveredBand)
    {
        hoveredBand = hit;
        setMouseCursor (hit >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void EQCanvas::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int hit = hitTestNode (e.position);
    if (hit >= 0)
    {
        if (onBeforeCurveEdit) onBeforeCurveEdit();
        const bool wasBypassed = getBandParam (hit, "bypass") >= 0.5f;
        setBandParam (hit, "bypass", wasBypassed ? 0.0f : 1.0f);
        repaint();
    }
    else if (zoomFactor > 1.02f || std::abs (dbRangeHalf - 24.0f) > 0.5f)
    {
        resetZoomAndPan();
    }
}

void EQCanvas::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    // Ctrl + Wheel => Zoom EQ graph centered on mouse frequency (Shift+Ctrl => vertical dB zoom)
    if (e.mods.isCtrlDown())
    {
        if (e.mods.isShiftDown())
        {
            if (wheel.deltaY > 0.0f)      dbRangeHalf = (dbRangeHalf > 24.0f) ? 24.0f : 12.0f;
            else if (wheel.deltaY < 0.0f) dbRangeHalf = (dbRangeHalf < 24.0f) ? 24.0f : 36.0f;
            repaint();
            return;
        }

        const auto plot = getPlotArea();
        const float mouseNorm = std::clamp ((e.position.x - plot.getX()) / std::max (1.0f, plot.getWidth()), 0.0f, 1.0f);
        const float oldSpan = 1.0f / std::max (1.0f, zoomFactor);
        const float anchorLog = (viewCenterLog - oldSpan * 0.5f) + mouseNorm * oldSpan;

        const float factor = (wheel.deltaY > 0.0f) ? 1.25f : 0.80f;
        zoomFactor = std::clamp (zoomFactor * factor, 1.0f, 8.0f);

        const float newSpan = 1.0f / zoomFactor;
        viewCenterLog = anchorLog + (0.5f - mouseNorm) * newSpan;
        clampPan();
        repaint();
        return;
    }

    const int target = (hoveredBand >= 0) ? hoveredBand : selectedBand;
    if (getBandParam (target, "enabled") < 0.5f)
        return;

    const float curQ = getBandParam (target, "q");
    const float factor = (wheel.deltaY > 0.0f) ? 1.12f : 0.89f;
    setBandParam (target, "q", std::clamp (curQ * factor, 0.1f, 18.0f));
    repaint();
}

void EQCanvas::enableNextBandAt (juce::Point<float> pos)
{
    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        if (getBandParam (i, "enabled") < 0.5f)
        {
            float freq = xToFreq (pos.x);
            if (audioProcessor.apvts.getRawParameterValue ("noteSnap")->load() >= 0.5f)
                freq = meridia::snapFrequencyToMusicalOrStd (freq);

            setBandParam (i, "enabled", 1.0f);
            setBandParam (i, "bypass", 0.0f);
            setBandParam (i, "freq", freq);
            setBandParam (i, "gain", yToDb (pos.y));
            setBandParam (i, "type", static_cast<float> (meridia::FilterType::Bell));
            selectedBand = i;
            draggingBand = i;
            dragUndoCommitted = true;
            if (onBandSelected) onBandSelected (selectedBand);
            repaint();
            return;
        }
    }
}

void EQCanvas::showNodeContextMenu (int bandIndex)
{
    juce::PopupMenu menu;

    juce::PopupMenu typeMenu;
    const auto& types = meridia::getFilterTypeNames();
    const int curType = static_cast<int> (std::lround (getBandParam (bandIndex, "type")));
    for (int t = 0; t < types.size(); ++t)
        typeMenu.addItem (100 + t, types[t], true, t == curType);
    menu.addSubMenu ("Filter type", typeMenu);

    juce::PopupMenu chMenu;
    const auto& chs = meridia::getChannelNames();
    const int curCh = static_cast<int> (std::lround (getBandParam (bandIndex, "ch")));
    for (int c = 0; c < chs.size(); ++c)
        chMenu.addItem (200 + c, chs[c], true, c == curCh);
    menu.addSubMenu ("Channel", chMenu);

    juce::PopupMenu slopeMenu;
    const auto& slopes = meridia::getSlopeNames();
    const int curSlope = static_cast<int> (std::lround (getBandParam (bandIndex, "slope")));
    for (int s = 0; s < slopes.size(); ++s)
        slopeMenu.addItem (300 + s, slopes[s], true, s == curSlope);
    menu.addSubMenu ("Slope", slopeMenu);

    menu.addSeparator();
    const bool dynOn    = getBandParam (bandIndex, "dyn") >= 0.5f;
    const bool extOn    = getBandParam (bandIndex, "extSC") >= 0.5f;
    const bool matchOn  = getBandParam (bandIndex, "gainMatch") >= 0.5f;
    const bool soloOn   = getBandParam (bandIndex, "solo") >= 0.5f;
    const bool phaseOn  = getBandParam (bandIndex, "phase") >= 0.5f;
    const bool bypassOn = getBandParam (bandIndex, "bypass") >= 0.5f;

    menu.addItem (401, "Dynamic EQ", true, dynOn);
    menu.addItem (407, "External Sidechain", true, extOn);
    menu.addItem (408, "Gain Match band", true, matchOn);
    menu.addItem (402, "Solo band", true, soloOn);
    menu.addItem (403, "Phase invert", true, phaseOn);
    menu.addItem (404, "Bypass band", true, bypassOn);
    menu.addSeparator();
    menu.addItem (405, "Reset gain to 0 dB");
    menu.addItem (406, "Disable band", bandIndex >= 0);

    menu.showMenuAsync (juce::PopupMenu::Options(), [this, bandIndex, dynOn, extOn, matchOn, soloOn, phaseOn, bypassOn] (int result)
    {
        if (result == 0)
            return;
        if (onBeforeCurveEdit) onBeforeCurveEdit();

        if (result >= 100 && result < 110)      setBandParam (bandIndex, "type", static_cast<float> (result - 100));
        else if (result >= 200 && result < 210) setBandParam (bandIndex, "ch", static_cast<float> (result - 200));
        else if (result >= 300 && result < 310) setBandParam (bandIndex, "slope", static_cast<float> (result - 300));
        else if (result == 401)                 setBandParam (bandIndex, "dyn", dynOn ? 0.0f : 1.0f);
        else if (result == 402)                 setBandParam (bandIndex, "solo", soloOn ? 0.0f : 1.0f);
        else if (result == 403)                 setBandParam (bandIndex, "phase", phaseOn ? 0.0f : 1.0f);
        else if (result == 404)                 setBandParam (bandIndex, "bypass", bypassOn ? 0.0f : 1.0f);
        else if (result == 405)                 setBandParam (bandIndex, "gain", 0.0f);
        else if (result == 406)                 setBandParam (bandIndex, "enabled", 0.0f);
        else if (result == 407)                 setBandParam (bandIndex, "extSC", extOn ? 0.0f : 1.0f);
        else if (result == 408)                 setBandParam (bandIndex, "gainMatch", matchOn ? 0.0f : 1.0f);
        repaint();
    });
}
