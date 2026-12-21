#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Parameters.h"
#include <functional>

class EQCanvas : public juce::Component,
                 public juce::SettableTooltipClient,
                 private juce::Timer
{
public:
    explicit EQCanvas (MeridiaAudioProcessor& processor);

    void setSelectedBand (int index);
    int getSelectedBand() const noexcept { return selectedBand; }

    void setSpacePanActive (bool active);
    void setExpandedStyle (bool expanded) noexcept { expandedCardShadow = expanded; repaint(); }
    void resetZoomAndPan();
    bool isZoomed() const noexcept { return viewSpanLog > 0.0f && zoomFactor > 1.005f; }

    std::function<void (int)> onBandSelected;
    std::function<void()> onBeforeCurveEdit; // Fires once before drag/menu/add for Undo snapshot

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    void timerCallback() override;
    void drawSpectrumFill (juce::Graphics& g, juce::Rectangle<float> plot,
                           meridia::SpectrumAnalyzer& analyzer,
                           juce::Colour fillCol, juce::Colour strokeCol,
                           bool drawStroke) const;
    void drawReferenceCurve (juce::Graphics& g, juce::Rectangle<float> plot) const;

    juce::Rectangle<float> getPlotArea() const noexcept;
    float getVisibleMinFreq() const noexcept;
    float getVisibleMaxFreq() const noexcept;
    float freqToX (float freqHz) const noexcept;
    float xToFreq (float x) const noexcept;
    float dbToY (float db) const noexcept;
    float yToDb (float y) const noexcept;

    int hitTestNode (juce::Point<float> pos) const noexcept;
    void showNodeContextMenu (int bandIndex);
    void setBandParam (int bandIndex, const juce::String& suffix, float plainValue);
    float getBandParam (int bandIndex, const juce::String& suffix) const;
    void enableNextBandAt (juce::Point<float> pos);
    void clampPan();

    MeridiaAudioProcessor& audioProcessor;
    int selectedBand = 3;
    int hoveredBand = -1;
    int draggingBand = -1;
    bool expandedCardShadow = false;

    // Phase 3 Zoom & Pan state (log10 Hz space)
    float zoomFactor = 1.0f;       // 1.0 .. 8.0
    float viewCenterLog = 0.5f;    // 0 .. 1 normalized across 20..20k
    float viewSpanLog = 1.0f;
    float dbRangeHalf = 24.0f;     // ±12 / ±24 / ±36

    bool spaceHeld = false;
    bool panning = false;
    float panStartMouseX = 0.0f;
    float panStartCenter = 0.5f;
    bool dragUndoCommitted = false;
};
