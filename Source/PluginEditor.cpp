#include "PluginEditor.h"
#include "Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr int kBaseW = 1040;
constexpr int kBaseH = 600;
constexpr int kTopBarH = 44;
} // namespace

// =============================================================================
// LevelMeterCard: 22-segment discrete IN / OUT LED ladder
// =============================================================================
LevelMeterCard::LevelMeterCard (MeridiaAudioProcessor& p) : processor (p)
{
    setTooltip ("Medidores de pico IN/OUT (clic para reiniciar clip)");
    startTimerHz (30);
}

void LevelMeterCard::setCompactMode (bool compact, bool withShadow) noexcept
{
    compactMode = compact;
    cardShadow = withShadow;
    repaint();
}

void LevelMeterCard::timerCallback()
{
    inDb = processor.getInputPeakDb();
    outDb = processor.getOutputPeakDb();
    if (inDb >= 0.0f)  inClip = true;
    if (outDb >= 0.0f) outClip = true;
    repaint();
}

void LevelMeterCard::mouseDown (const juce::MouseEvent&)
{
    inClip = false;
    outClip = false;
    repaint();
}

void LevelMeterCard::drawLadder (juce::Graphics& g, juce::Rectangle<float> r, float db, bool& clipFlag)
{
    constexpr int kSegments = 22;
    const float gap = 2.5f;
    const float segH = (r.getHeight() - gap * static_cast<float> (kSegments - 1)) / static_cast<float> (kSegments);
    const float norm = std::clamp ((db + 60.0f) / 66.0f, 0.0f, 1.0f);
    const int litCount = static_cast<int> (std::lround (norm * static_cast<float> (kSegments)));

    for (int i = 0; i < kSegments; ++i)
    {
        const float y = r.getBottom() - static_cast<float> (i + 1) * segH - static_cast<float> (i) * gap;
        const juce::Rectangle<float> seg (r.getX(), y, r.getWidth(), segH);

        if (i < litCount)
        {
            const float segDb = -60.0f + (static_cast<float> (i + 1) / static_cast<float> (kSegments)) * 66.0f;
            if (clipFlag && i == kSegments - 1)
                g.setColour (meridia::Colours::danger);
            else if (segDb >= -6.0f)
                g.setColour (meridia::Colours::amber);
            else
                g.setColour (meridia::Colours::cream);
        }
        else
        {
            g.setColour (juce::Colour (0xff23262c));
        }
        g.fillRoundedRectangle (seg, 1.2f);
    }
}

void LevelMeterCard::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    meridia::drawFloatingCard (g, bounds, 10.0f, cardShadow);

    auto fmt = [] (float db) -> juce::String
    {
        if (db <= -59.5f) return "-∞";
        return juce::String (db, 1);
    };

    if (compactMode)
    {
        const float colW = 14.0f;
        const float ladderTop = 36.0f;
        const float ladderH = bounds.getHeight() - 72.0f;
        const float inX = bounds.getCentreX() - colW - 6.0f;
        const float outX = bounds.getCentreX() + 6.0f;

        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.setColour (meridia::Colours::textMuted);
        g.drawText ("IN",  juce::Rectangle<float> (inX - 6.0f, 14.0f, colW + 12.0f, 14.0f), juce::Justification::centred);
        g.drawText ("OUT", juce::Rectangle<float> (outX - 6.0f, 14.0f, colW + 12.0f, 14.0f), juce::Justification::centred);

        drawLadder (g, { inX, ladderTop, colW, ladderH }, inDb, inClip);
        drawLadder (g, { outX, ladderTop, colW, ladderH }, outDb, outClip);

        g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
        g.setColour (meridia::Colours::cream);
        g.drawText (fmt (inDb),  juce::Rectangle<float> (2.0f, bounds.getBottom() - 24.0f, bounds.getWidth() * 0.5f - 2.0f, 14.0f), juce::Justification::centred);
        g.drawText (fmt (outDb), juce::Rectangle<float> (bounds.getCentreX(), bounds.getBottom() - 24.0f, bounds.getWidth() * 0.5f - 2.0f, 14.0f), juce::Justification::centred);
        return;
    }

    g.setColour (meridia::Colours::textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText ("LEVEL", juce::Rectangle<float> (16.0f, 14.0f, 120.0f, 14.0f), juce::Justification::left);

    const float colW = 20.0f;
    const float ladderTop = 58.0f;
    const float ladderH = bounds.getHeight() - 102.0f;
    const float inX = 24.0f;
    const float outX = bounds.getWidth() - 24.0f - colW;

    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.setColour (meridia::Colours::textMuted);
    g.drawText ("IN",  juce::Rectangle<float> (inX - 6.0f, 36.0f, colW + 12.0f, 14.0f), juce::Justification::centred);
    g.drawText ("OUT", juce::Rectangle<float> (outX - 6.0f, 36.0f, colW + 12.0f, 14.0f), juce::Justification::centred);

    drawLadder (g, { inX, ladderTop, colW, ladderH }, inDb, inClip);
    drawLadder (g, { outX, ladderTop, colW, ladderH }, outDb, outClip);

    static const std::array<const char*, 7> scaleLabels = { "+6", "0", "-6", "-12", "-24", "-48", "-∞" };
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.setColour (meridia::Colours::textFaint);
    for (size_t i = 0; i < scaleLabels.size(); ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (scaleLabels.size() - 1);
        const float sy = ladderTop + t * (ladderH - 6.0f);
        g.drawText (scaleLabels[i], juce::Rectangle<float> (bounds.getCentreX() - 18.0f, sy - 6.0f, 36.0f, 12.0f),
                    juce::Justification::centred);
    }

    auto fmtDb = [] (float db) -> juce::String
    {
        if (db <= -59.5f) return "-∞";
        return juce::String (db, 1) + " dB";
    };
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.setColour (meridia::Colours::cream);
    g.drawText (fmtDb (inDb),  juce::Rectangle<float> (4.0f, bounds.getBottom() - 28.0f, 66.0f, 16.0f), juce::Justification::centred);
    g.drawText (fmtDb (outDb), juce::Rectangle<float> (bounds.getWidth() - 70.0f, bounds.getBottom() - 28.0f, 66.0f, 16.0f), juce::Justification::centred);
}

// =============================================================================
// OnboardingBanner: Dismissible first-run shortcut tips
// =============================================================================
OnboardingBanner::OnboardingBanner()
{
    closeBtn.onClick = [this]
    {
        if (onDismiss)
            onDismiss();
    };
    addAndMakeVisible (closeBtn);
}

void OnboardingBanner::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    meridia::drawFloatingCard (g, b, 8.0f, true);
    g.setColour (meridia::Colours::amber);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("GUÍA RÁPIDA:", juce::Rectangle<float> (14.0f, 6.0f, 92.0f, b.getHeight() - 12.0f), juce::Justification::centredLeft);

    g.setColour (meridia::Colours::cream);
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    g.drawText ("Ctrl+Rueda: Zoom · Espacio/Clic medio: Pan · Flechas: Ajuste fino (Shift grueso) · Ctrl+Clic: Reset 0 dB · Ctrl+Z/Y: Deshacer/Rehacer · F11 / doble clic barra: Expandir",
                juce::Rectangle<float> (102.0f, 4.0f, b.getWidth() - 208.0f, b.getHeight() - 8.0f),
                juce::Justification::centredLeft, true);
}

void OnboardingBanner::resized()
{
    closeBtn.setBounds (getWidth() - 96, (getHeight() - 24) / 2, 84, 24);
}

// =============================================================================
// MeridiaAudioProcessorEditor
// =============================================================================
MeridiaAudioProcessorEditor::MeridiaAudioProcessorEditor (MeridiaAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      eqCanvas (p),
      levelCard (p)
{
    setLookAndFeel (&lookAndFeel);
    setWantsKeyboardFocus (true);

    // Brand wordmark
    brandPrefix.setText ("KRONOSON", juce::dontSendNotification);
    brandPrefix.setFont (juce::Font (juce::FontOptions (10.0f).withKerningFactor (0.14f)));
    brandPrefix.setColour (juce::Label::textColourId, meridia::Colours::textMuted);
    addAndMakeVisible (brandPrefix);

    brandName.setText ("Meridia", juce::dontSendNotification);
    brandName.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 23.0f, juce::Font::plain)));
    brandName.setColour (juce::Label::textColourId, meridia::Colours::cream);
    addAndMakeVisible (brandName);

    // Preset selector (Factory + User Folder)
    presetNameBtn.setButtonText (audioProcessor.getProgramName (audioProcessor.getCurrentProgram()));
    presetNameBtn.setTooltip ("Selecciona presets de fábrica o de tu carpeta local de usuario");
    presetNameBtn.onClick = [this] { showPresetMenu(); };

    prevPresetBtn.onClick = [this]
    {
        const int n = audioProcessor.getNumPrograms();
        const int idx = (audioProcessor.getCurrentProgram() - 1 + n) % n;
        audioProcessor.setCurrentProgram (idx);
        presetNameBtn.setButtonText (audioProcessor.getProgramName (idx));
        updateUndoRedoButtons();
        refreshReadouts();
    };
    nextPresetBtn.onClick = [this]
    {
        const int n = audioProcessor.getNumPrograms();
        const int idx = (audioProcessor.getCurrentProgram() + 1) % n;
        audioProcessor.setCurrentProgram (idx);
        presetNameBtn.setButtonText (audioProcessor.getProgramName (idx));
        updateUndoRedoButtons();
        refreshReadouts();
    };

    // Real A/B state slots
    slotABtn.setTooltip ("Slot de comparación A (estado real persistente)");
    slotBBtn.setTooltip ("Slot de comparación B (estado real persistente)");
    copyBtn.setTooltip ("Copia el estado real activo hacia el otro slot A/B");
    slotABtn.onClick = [this] { audioProcessor.setABSlot (false); updateABButtons(); refreshReadouts(); };
    slotBBtn.onClick = [this] { audioProcessor.setABSlot (true); updateABButtons(); refreshReadouts(); };
    copyBtn.onClick  = [this]
    {
        audioProcessor.copyActiveToOtherAB();
        copyBtn.setButtonText (audioProcessor.isUsingSlotB() ? "→A" : "→B");
        copyFeedbackTicks = 24;
    };
    updateABButtons();

    // Phase 3 Undo/Redo, .keq File I/O, EQ Match
    undoBtn.setTooltip ("Deshacer cambio de curva (Ctrl+Z)");
    redoBtn.setTooltip ("Rehacer cambio de curva (Ctrl+Y / Ctrl+Shift+Z)");
    fileMenuBtn.setTooltip ("Exportar/Importar curva .keq (JSON) y presets de usuario");
    matchMenuBtn.setTooltip ("EQ Matching: cargar audio referencia o capturar curva");

    undoBtn.onClick = [this] { if (audioProcessor.performUndo()) { updateUndoRedoButtons(); refreshReadouts(); } };
    redoBtn.onClick = [this] { if (audioProcessor.performRedo()) { updateUndoRedoButtons(); refreshReadouts(); } };
    fileMenuBtn.onClick = [this] { showFileMenu(); };
    matchMenuBtn.onClick = [this] { showMatchMenu(); };

    // Top bar toggles
    deltaBtn.setClickingTogglesState (true);
    deltaBtn.setTooltip ("Delta Listen: escucha únicamente la diferencia aplicada por el EQ");
    deltaBtn.setColour (juce::TextButton::buttonOnColourId, meridia::Colours::mint);
    deltaBtn.setColour (juce::TextButton::textColourOnId, meridia::Colours::darkInk);
    deltaAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "deltaListen", deltaBtn);

    snapBtn.setClickingTogglesState (true);
    snapBtn.setTooltip ("Snap: ajusta frecuencias a notas musicales o centros ISO estándar");
    snapAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "noteSnap", snapBtn);

    freezeBtn.setClickingTogglesState (true);
    freezeBtn.setTooltip ("Freeze: congela el espectro FFT");
    freezeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "analyzerFreeze", freezeBtn);

    lpBtn.setClickingTogglesState (true);
    lpBtn.setTooltip ("Linear Phase (FIR mastering con compensación real PDC de 1024 muestras)");
    lpBtn.setColour (juce::TextButton::buttonOnColourId, meridia::Colours::mint);
    lpBtn.setColour (juce::TextButton::textColourOnId, meridia::Colours::darkInk);
    lpAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "linearPhase", lpBtn);

    resBox.addItemList ({ "Low", "Med", "High" }, 1);
    resBox.setTooltip ("Resolución FFT del analizador (1024 / 2048 / 4096)");
    resAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "analyzerRes", resBox);

    osBox.addItemList ({ "1x", "2x", "4x" }, 1);
    osBox.setTooltip ("Oversampling interno 64-bit con latencia PDC");
    osAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "oversampling", osBox);

    cpuLabel.setText ("0%", juce::dontSendNotification);
    cpuLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    cpuLabel.setColour (juce::Label::textColourId, meridia::Colours::textMuted);
    cpuLabel.setJustificationType (juce::Justification::centredRight);
    cpuLabel.setTooltip ("Uso estimado de CPU (muestra SLEEP en auto-bypass por silencio)");

    expandBtn.setTooltip ("Alternar vista expandida (F11 o doble clic en barra superior)");
    expandBtn.onClick = [this] { toggleExpandedMode(); };

    helpBtn.setTooltip ("Mostrar/ocultar guía rápida y atajos de teclado");
    helpBtn.onClick = [this]
    {
        onboardingBanner.setVisible (! onboardingBanner.isVisible());
        resized();
    };

    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "bypass", bypassBtn);

    for (auto* c : std::initializer_list<juce::Component*> {
             &prevPresetBtn, &presetNameBtn, &nextPresetBtn,
             &slotABtn, &slotBBtn, &copyBtn,
             &undoBtn, &redoBtn, &fileMenuBtn, &matchMenuBtn,
             &deltaBtn, &snapBtn, &freezeBtn, &lpBtn, &resBox, &osBox,
             &cpuLabel, &expandBtn, &helpBtn, &bypassBtn,
             &eqCanvas, &levelCard })
    {
        addAndMakeVisible (c);
    }

    onboardingBanner.onDismiss = [this]
    {
        onboardingBanner.setVisible (false);
        audioProcessor.setOnboardingDismissed (true);
        resized();
    };
    addChildComponent (onboardingBanner);
    onboardingBanner.setVisible (! audioProcessor.isOnboardingDismissed());

    eqCanvas.onBandSelected = [this] (int idx) { selectBand (idx); };
    eqCanvas.onBeforeCurveEdit = [this]
    {
        audioProcessor.pushUndoSnapshot();
        updateUndoRedoButtons();
    };

    // Bottom tabs
    tabBandBtn.onClick    = [this] { switchTab (BottomTab::Band); };
    tabDynBtn.onClick     = [this] { switchTab (BottomTab::Dynamics); };
    tabRoutingBtn.onClick = [this] { switchTab (BottomTab::Routing); };
    addAndMakeVisible (tabBandBtn);
    addAndMakeVisible (tabDynBtn);
    addAndMakeVisible (tabRoutingBtn);

    // Band knobs
    setupKnob (kFreq, "Freq", [] (float v) { return meridia::formatFrequency (v); }, "Frecuencia central (doble clic en valor para editar)");
    setupKnob (kGain, "Gain", [] (float v) { return meridia::formatDb (v); },        "Ganancia (-24 a +24 dB)");
    setupKnob (kQ,    "Q",    [] (float v) { return juce::String (v, 1); },         "Factor Q / ancho de banda");

    // 4x2 Filter Type buttons (includes Tilt & All-pass)
    const auto& typeNames = meridia::getFilterTypeNames();
    for (int i = 0; i < 8; ++i)
    {
        auto& btn = filterTypeBtns[static_cast<size_t> (i)];
        btn.setButtonText (typeNames[i]);
        btn.onClick = [this, i]
        {
            audioProcessor.pushUndoSnapshot();
            if (auto* p = audioProcessor.apvts.getParameter (meridia::bandParamId (selectedBand, "type")))
                p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (i)));
            updateFilterTypeButtons();
            updateUndoRedoButtons();
        };
        addAndMakeVisible (btn);
    }

    // Slope, Solo, Bypass, Phase
    slopeBox.addItemList (meridia::getSlopeNames(), 1);
    slopeBox.onChange = [this]
    {
        const int idx = slopeBox.getSelectedId() - 1;
        if (idx >= 0)
            if (auto* p = audioProcessor.apvts.getParameter (meridia::bandParamId (selectedBand, "slope")))
                p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (idx)));
    };
    bandSoloBtn.setClickingTogglesState (true);
    bandBypassBtn.setClickingTogglesState (true);
    bandPhaseBtn.setClickingTogglesState (true);
    addAndMakeVisible (slopeBox);
    addAndMakeVisible (bandSoloBtn);
    addAndMakeVisible (bandBypassBtn);
    addAndMakeVisible (bandPhaseBtn);

    // Dynamics knobs + Phase 2 switches
    setupKnob (kThresh,  "Threshold", [] (float v) { return meridia::formatDb (v, false); }, "Umbral del detector paso banda");
    setupKnob (kRange,   "Range",     [] (float v) { return meridia::formatDb (v, true); },  "Rango dinámico");
    setupKnob (kAttack,  "Attack",    [] (float v) { return meridia::formatMs (v); },        "Ataque de envolvente");
    setupKnob (kRelease, "Release",   [] (float v) { return meridia::formatMs (v); },        "Liberación de envolvente");

    extScToggle.setTooltip ("Usa el bus Sidechain externo del DAW");
    softClipToggle.setTooltip ("Limitador soft-clip en bandas dinámicas");
    gainMatchToggle.setTooltip ("Compensación RMS transparente por banda");

    extScLedLabel.setText ("SC: Int", juce::dontSendNotification);
    extScLedLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    extScLedLabel.setColour (juce::Label::textColourId, meridia::Colours::textFaint);
    extScLedLabel.setJustificationType (juce::Justification::centredLeft);

    dynGrReadout.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    dynGrReadout.setColour (juce::Label::textColourId, meridia::Colours::mint);
    dynGrReadout.setJustificationType (juce::Justification::centredLeft);

    for (auto* c : std::initializer_list<juce::Component*> {
             &dynToggle, &extScToggle, &softClipToggle, &gainMatchToggle, &extScLedLabel, &dynGrReadout })
    {
        addAndMakeVisible (c);
    }

    // Routing controls + Phase 3 Auto-Bypass on silence
    const auto& chNames = meridia::getChannelNames();
    for (int i = 0; i < 5; ++i)
    {
        auto& btn = channelBtns[static_cast<size_t> (i)];
        btn.setButtonText (chNames[i]);
        btn.onClick = [this, i]
        {
            audioProcessor.pushUndoSnapshot();
            if (auto* p = audioProcessor.apvts.getParameter (meridia::bandParamId (selectedBand, "ch")))
                p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (i)));
            updateChannelButtons();
            updateUndoRedoButtons();
        };
        addAndMakeVisible (btn);
    }
    autoGainAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "autoGain", autoGainToggle);
    globalPhaseAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "globalPhase", globalPhaseToggle);
    msOverlayAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "analyzerMS", msOverlayToggle);
    analyzerBox.addItemList ({ "Analyzer: Post", "Analyzer: Pre" }, 1);
    analyzerAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "analyzerMode", analyzerBox);

    autoBypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "autoBypassOn", autoBypassToggle);
    abThreshSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    abThreshSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    abThreshSlider.setTooltip ("Umbral de silencio para Auto-Bypass");
    abThreshSlider.onValueChange = [this] { abThreshValLabel.setText ("Thr " + juce::String (static_cast<int> (std::lround (abThreshSlider.getValue()))) + " dB", juce::dontSendNotification); };
    abThreshAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "autoBypassThresh", abThreshSlider);

    abHoldSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    abHoldSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    abHoldSlider.setTooltip ("Tiempo de espera antes de entrar en ahorro de CPU");
    abHoldSlider.onValueChange = [this] { abHoldValLabel.setText ("Hold " + juce::String (static_cast<int> (std::lround (abHoldSlider.getValue()))) + " ms", juce::dontSendNotification); };
    abHoldAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "autoBypassHoldMs", abHoldSlider);

    for (auto* lbl : { &abThreshValLabel, &abHoldValLabel })
    {
        lbl->setFont (juce::Font (juce::FontOptions (10.0f)));
        lbl->setColour (juce::Label::textColourId, meridia::Colours::textMuted);
        lbl->setJustificationType (juce::Justification::centredLeft);
    }

    for (auto* c : std::initializer_list<juce::Component*> {
             &autoGainToggle, &globalPhaseToggle, &msOverlayToggle, &analyzerBox,
             &autoBypassToggle, &abThreshSlider, &abThreshValLabel, &abHoldSlider, &abHoldValLabel })
    {
        addAndMakeVisible (c);
    }

    // Always-visible Output & Mix sliders
    outputTitleLabel.setText ("Output", juce::dontSendNotification);
    outputTitleLabel.setFont (juce::Font (juce::FontOptions (11.5f)));
    outputTitleLabel.setColour (juce::Label::textColourId, meridia::Colours::textMuted);
    outputValLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    outputValLabel.setColour (juce::Label::textColourId, meridia::Colours::cream);
    outputValLabel.setJustificationType (juce::Justification::centredRight);
    outputSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    outputSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    outputSlider.onValueChange = [this] { outputValLabel.setText (meridia::formatDb (static_cast<float> (outputSlider.getValue())), juce::dontSendNotification); };
    outputAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "output", outputSlider);

    mixTitleLabel.setText ("Mix", juce::dontSendNotification);
    mixTitleLabel.setFont (juce::Font (juce::FontOptions (11.5f)));
    mixTitleLabel.setColour (juce::Label::textColourId, meridia::Colours::textMuted);
    mixValLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    mixValLabel.setColour (juce::Label::textColourId, meridia::Colours::cream);
    mixValLabel.setJustificationType (juce::Justification::centredRight);
    mixSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    mixSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    mixSlider.onValueChange = [this] { mixValLabel.setText (juce::String (static_cast<int> (std::lround (mixSlider.getValue()))) + "%", juce::dontSendNotification); };
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "mix", mixSlider);

    for (auto* c : std::initializer_list<juce::Component*> {
             &outputTitleLabel, &outputValLabel, &outputSlider,
             &mixTitleLabel, &mixValLabel, &mixSlider })
    {
        addAndMakeVisible (c);
    }

    selectBand (3);
    switchTab (BottomTab::Band);
    updateUndoRedoButtons();
    outputSlider.onValueChange();
    mixSlider.onValueChange();
    abThreshSlider.onValueChange();
    abHoldSlider.onValueChange();

    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        audioProcessor.apvts.addParameterListener (meridia::bandParamId (i, "type"), this);
        audioProcessor.apvts.addParameterListener (meridia::bandParamId (i, "ch"), this);
        audioProcessor.apvts.addParameterListener (meridia::bandParamId (i, "slope"), this);
    }

    startTimerHz (20);
    setResizable (true, true);
    setResizeLimits (900, 500, 2560, 1440);

    const bool startExpanded = audioProcessor.apvts.getRawParameterValue ("expandedMode")->load() >= 0.5f;
    if (startExpanded)
        applyExpandedState (true, false);
    else
        setSize (kBaseW, kBaseH);
}

MeridiaAudioProcessorEditor::~MeridiaAudioProcessorEditor()
{
    for (int i = 0; i < meridia::kMaxBands; ++i)
    {
        audioProcessor.apvts.removeParameterListener (meridia::bandParamId (i, "type"), this);
        audioProcessor.apvts.removeParameterListener (meridia::bandParamId (i, "ch"), this);
        audioProcessor.apvts.removeParameterListener (meridia::bandParamId (i, "slope"), this);
    }
    setLookAndFeel (nullptr);
}

void MeridiaAudioProcessorEditor::setupKnob (EditableKnob& k, const juce::String& name,
                                             std::function<juce::String (float)> fmt,
                                             const juce::String& tip)
{
    k.formatter = std::move (fmt);
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.slider.setTooltip (tip);
    k.slider.onDragStart = [this] { audioProcessor.pushUndoSnapshot(); updateUndoRedoButtons(); };
    k.slider.onValueChange = [this, &k]
    {
        if (k.formatter)
            k.valueLabel.setText (k.formatter (static_cast<float> (k.slider.getValue())), juce::dontSendNotification);
    };

    k.nameLabel.setText (name, juce::dontSendNotification);
    k.nameLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    k.nameLabel.setColour (juce::Label::textColourId, meridia::Colours::textMuted);
    k.nameLabel.setJustificationType (juce::Justification::centred);

    k.valueLabel.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    k.valueLabel.setColour (juce::Label::textColourId, meridia::Colours::cream);
    k.valueLabel.setJustificationType (juce::Justification::centred);
    k.valueLabel.setEditable (false, true, false);

    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.nameLabel);
    addAndMakeVisible (k.valueLabel);
}

void MeridiaAudioProcessorEditor::attachEditableValue (EditableKnob& k, const juce::String& paramId)
{
    k.valueLabel.onTextChange = [this, &k, paramId]
    {
        audioProcessor.pushUndoSnapshot();
        const float parsed = k.valueLabel.getText().retainCharacters ("-0123456789.").getFloatValue();
        const bool isKhz = k.valueLabel.getText().containsIgnoreCase ("k");
        const float plain = isKhz ? parsed * 1000.0f : parsed;
        if (auto* p = audioProcessor.apvts.getParameter (paramId))
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
        updateUndoRedoButtons();
    };
}

// =============================================================================
// Expanded / Fullscreen Mode (Pro-Q 4 style with Kronoson Floating Cards)
// =============================================================================
void MeridiaAudioProcessorEditor::toggleExpandedMode()
{
    applyExpandedState (! isExpanded, true);
}

void MeridiaAudioProcessorEditor::applyExpandedState (bool expand, bool updateParam)
{
    if (expand && ! isExpanded)
    {
        normalWidth = juce::jlimit (900, 1400, getWidth() > 0 ? getWidth() : kBaseW);
        normalHeight = juce::jlimit (500, 900, getHeight() > 0 ? getHeight() : kBaseH);
    }

    isExpanded = expand;
    expandBtn.setIcon (isExpanded ? meridia::IconType::Collapse : meridia::IconType::Expand);
    expandBtn.setToggleState (isExpanded, juce::dontSendNotification);
    freezeBtn.setButtonText (isExpanded ? "Freeze" : "Frz");
    lpBtn.setButtonText (isExpanded ? "Lin-Phase" : "LP");
    eqCanvas.setExpandedStyle (isExpanded);
    levelCard.setCompactMode (isExpanded, isExpanded);

    if (updateParam)
    {
        if (auto* p = audioProcessor.apvts.getParameter ("expandedMode"))
            p->setValueNotifyingHost (isExpanded ? 1.0f : 0.0f);
    }

    if (isExpanded)
    {
        const auto* disp = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
        if (disp == nullptr)
            disp = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();

        if (disp != nullptr)
        {
            const auto area = disp->userArea;
            setSize (juce::jlimit (1200, 2400, area.getWidth() - 40),
                     juce::jlimit (700, 1360, area.getHeight() - 80));
        }
        else
        {
            setSize (1560, 900);
        }
    }
    else
    {
        setSize (normalWidth, normalHeight);
    }
    repaint();
}

void MeridiaAudioProcessorEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Double-click empty top bar toggles Expanded Mode
    if (topBarBounds.contains (e.getPosition()))
        toggleExpandedMode();
}

// =============================================================================
// Keyboard Shortcuts (Arrows fine, Shift coarse, Ctrl reset, Undo/Redo, F11)
// =============================================================================
void MeridiaAudioProcessorEditor::nudgeSelectedBand (float freqFactor, float gainDeltaDb, float qFactor)
{
    auto nudgeFloat = [this] (const juce::String& suffix, std::function<float (float)> fn)
    {
        const auto id = meridia::bandParamId (selectedBand, suffix);
        if (auto* p = audioProcessor.apvts.getParameter (id))
        {
            const float cur = audioProcessor.apvts.getRawParameterValue (id)->load();
            p->setValueNotifyingHost (p->convertTo0to1 (fn (cur)));
        }
    };

    if (std::abs (freqFactor - 1.0f) > 1.0e-4f)
        nudgeFloat ("freq", [freqFactor] (float v) { return std::clamp (v * freqFactor, 20.0f, 20000.0f); });
    if (std::abs (gainDeltaDb) > 1.0e-4f)
        nudgeFloat ("gain", [gainDeltaDb] (float v) { return std::clamp (v + gainDeltaDb, -24.0f, 24.0f); });
    if (std::abs (qFactor - 1.0f) > 1.0e-4f)
        nudgeFloat ("q", [qFactor] (float v) { return std::clamp (v * qFactor, 0.1f, 18.0f); });
}

bool MeridiaAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    const bool shift = mods.isShiftDown();
    const bool ctrl = mods.isCtrlDown() || mods.isCommandDown();

    if (key == juce::KeyPress::F11Key)
    {
        toggleExpandedMode();
        return true;
    }

    if (ctrl && (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z'))
    {
        if (shift ? audioProcessor.performRedo() : audioProcessor.performUndo())
        {
            updateUndoRedoButtons();
            refreshReadouts();
        }
        return true;
    }

    if (ctrl && (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y'))
    {
        if (audioProcessor.performRedo())
        {
            updateUndoRedoButtons();
            refreshReadouts();
        }
        return true;
    }

    if ((ctrl && key.getKeyCode() == '0') || key == juce::KeyPress::homeKey)
    {
        eqCanvas.resetZoomAndPan();
        return true;
    }

    if (ctrl && (key.getKeyCode() == 'R' || key.getKeyCode() == 'r'))
    {
        audioProcessor.pushUndoSnapshot();
        if (auto* p = audioProcessor.apvts.getParameter (meridia::bandParamId (selectedBand, "gain")))
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
        updateUndoRedoButtons();
        return true;
    }

    if (key == juce::KeyPress::leftKey)
    {
        if (ctrl) selectBand ((selectedBand - 1 + meridia::kMaxBands) % meridia::kMaxBands);
        else      nudgeSelectedBand (shift ? 0.92f : 0.99f, 0.0f, 1.0f);
        return true;
    }
    if (key == juce::KeyPress::rightKey)
    {
        if (ctrl) selectBand ((selectedBand + 1) % meridia::kMaxBands);
        else      nudgeSelectedBand (shift ? 1.087f : 1.01f, 0.0f, 1.0f);
        return true;
    }
    if (key == juce::KeyPress::upKey)
    {
        if (ctrl) nudgeSelectedBand (1.0f, 0.0f, shift ? 1.20f : 1.05f);
        else      nudgeSelectedBand (1.0f, shift ? 1.0f : 0.1f, 1.0f);
        return true;
    }
    if (key == juce::KeyPress::downKey)
    {
        if (ctrl) nudgeSelectedBand (1.0f, 0.0f, shift ? 0.83f : 0.95f);
        else      nudgeSelectedBand (1.0f, shift ? -1.0f : -0.1f, 1.0f);
        return true;
    }

    return false;
}

bool MeridiaAudioProcessorEditor::keyStateChanged (bool)
{
    eqCanvas.setSpacePanActive (juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey));
    return false;
}

// =============================================================================
// Popup Menus: Factory + User Folder Presets, .keq Export/Import, EQ Match
// =============================================================================
void MeridiaAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto& presets = meridia::getFactoryPresets();
    menu.addSectionHeader ("Presets de fábrica");
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        menu.addItem (i + 1, presets[static_cast<size_t> (i)].name, true, i == audioProcessor.getCurrentProgram());

    const auto userFiles = audioProcessor.listUserPresetFiles();
    if (! userFiles.isEmpty())
    {
        menu.addSeparator();
        menu.addSectionHeader ("Presets de usuario (" + audioProcessor.getUserPresetsFolder().getFileName() + ")");
        for (int i = 0; i < userFiles.size(); ++i)
            menu.addItem (1000 + i, userFiles[i].getFileNameWithoutExtension());
    }

    menu.addSeparator();
    menu.addItem (2001, "Guardar preset de usuario...");
    menu.addItem (2002, "Cambiar carpeta de presets...");
    menu.addItem (2003, "Abrir carpeta en Explorador");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetNameBtn), [this, userFiles] (int res)
    {
        if (res >= 1 && res < 100)
        {
            audioProcessor.setCurrentProgram (res - 1);
            presetNameBtn.setButtonText (audioProcessor.getProgramName (res - 1));
            updateUndoRedoButtons();
            refreshReadouts();
        }
        else if (res >= 1000 && res < 1000 + userFiles.size())
        {
            const auto& f = userFiles[res - 1000];
            if (audioProcessor.loadUserPresetFile (f))
            {
                presetNameBtn.setButtonText (f.getFileNameWithoutExtension());
                updateUndoRedoButtons();
                refreshReadouts();
            }
        }
        else if (res == 2001)
        {
            showSaveUserPresetDialog();
        }
        else if (res == 2002)
        {
            activeChooser = std::make_unique<juce::FileChooser> ("Seleccionar carpeta de presets",
                                                                 audioProcessor.getUserPresetsFolder());
            activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                        [this] (const juce::FileChooser& fc)
            {
                const auto dir = fc.getResult();
                if (dir.isDirectory())
                    audioProcessor.setUserPresetsFolder (dir);
            });
        }
        else if (res == 2003)
        {
            const auto dir = audioProcessor.getUserPresetsFolder();
            if (! dir.exists())
                dir.createDirectory();
            dir.revealToUser();
        }
    });
}

void MeridiaAudioProcessorEditor::showSaveUserPresetDialog()
{
    auto* alert = new juce::AlertWindow ("Guardar preset de usuario",
                                         "Se guardará como archivo .keq en tu carpeta local de presets.",
                                         juce::MessageBoxIconType::NoIcon);
    alert->addTextEditor ("name", presetNameBtn.getButtonText(), "Nombre:");
    alert->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    alert->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    alert->enterModalState (true, juce::ModalCallbackFunction::create ([this, alert] (int res)
    {
        if (res == 1)
        {
            const auto name = alert->getTextEditorContents ("name").trim();
            if (name.isNotEmpty() && audioProcessor.saveUserPreset (name))
                presetNameBtn.setButtonText (name);
        }
    }), true);
}

void MeridiaAudioProcessorEditor::showFileMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("Curva EQ (.keq JSON)");
    menu.addItem (1, "Exportar curva (.keq)...");
    menu.addItem (2, "Importar curva (.keq)...");
    menu.addSeparator();
    menu.addItem (3, "Guardar en carpeta de presets...");
    menu.addItem (4, "Reiniciar zoom y pan (Ctrl+0)");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fileMenuBtn), [this] (int res)
    {
        if (res == 1)
        {
            activeChooser = std::make_unique<juce::FileChooser> ("Exportar curva Meridia",
                                                                 audioProcessor.getUserPresetsFolder().getChildFile ("MeridiaCurve.keq"),
                                                                 "*.keq");
            activeChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                            | juce::FileBrowserComponent::warnAboutOverwriting,
                                        [this] (const juce::FileChooser& fc)
            {
                auto target = fc.getResult();
                if (target != juce::File{})
                {
                    if (! target.hasFileExtension (".keq"))
                        target = target.withFileExtension (".keq");
                    audioProcessor.exportCurveToKeq (target);
                }
            });
        }
        else if (res == 2)
        {
            activeChooser = std::make_unique<juce::FileChooser> ("Importar curva Meridia",
                                                                 audioProcessor.getUserPresetsFolder(), "*.keq");
            activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                        [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f.existsAsFile() && audioProcessor.importCurveFromKeq (f))
                {
                    presetNameBtn.setButtonText (f.getFileNameWithoutExtension());
                    updateUndoRedoButtons();
                    refreshReadouts();
                }
            });
        }
        else if (res == 3)
        {
            showSaveUserPresetDialog();
        }
        else if (res == 4)
        {
            eqCanvas.resetZoomAndPan();
        }
    });
}

void MeridiaAudioProcessorEditor::showMatchMenu()
{
    const bool hasRef = audioProcessor.hasReferenceCurve();
    juce::PopupMenu menu;
    menu.addSectionHeader (hasRef ? ("Ref: " + audioProcessor.getReferenceLabel()) : "EQ Matching (FFT Analyzer)");
    menu.addItem (1, "Cargar audio de referencia (WAV/AIFF/FLAC)...");
    menu.addItem (2, "Capturar espectro actual como referencia");
    menu.addItem (3, "Exportar curva de referencia (.kref)...", hasRef);
    menu.addItem (4, "Importar curva de referencia (.kref)...");
    menu.addSeparator();
    menu.addItem (10, "Aplicar EQ Match (50% suave)", hasRef);
    menu.addItem (11, "Aplicar EQ Match (75% recomendado)", hasRef);
    menu.addItem (12, "Aplicar EQ Match (100% completo)", hasRef);
    menu.addSeparator();
    menu.addItem (20, "Limpiar curva de referencia", hasRef);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&matchMenuBtn), [this] (int res)
    {
        if (res == 1)
        {
            activeChooser = std::make_unique<juce::FileChooser> ("Cargar audio de referencia",
                                                                 juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                                 "*.wav;*.aif;*.aiff;*.flac;*.ogg");
            activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                        [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f.existsAsFile())
                {
                    audioProcessor.loadReferenceAudioFile (f);
                    eqCanvas.repaint();
                }
            });
        }
        else if (res == 2)
        {
            audioProcessor.captureCurrentAsReference();
            eqCanvas.repaint();
        }
        else if (res == 3)
        {
            activeChooser = std::make_unique<juce::FileChooser> ("Exportar referencia EQ",
                                                                 audioProcessor.getUserPresetsFolder().getChildFile ("Reference.kref"),
                                                                 "*.kref");
            activeChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                            | juce::FileBrowserComponent::warnAboutOverwriting,
                                        [this] (const juce::FileChooser& fc)
            {
                auto target = fc.getResult();
                if (target != juce::File{})
                {
                    if (! target.hasFileExtension (".kref"))
                        target = target.withFileExtension (".kref");
                    audioProcessor.exportReferenceCurve (target);
                }
            });
        }
        else if (res == 4)
        {
            activeChooser = std::make_unique<juce::FileChooser> ("Importar referencia EQ",
                                                                 audioProcessor.getUserPresetsFolder(), "*.kref");
            activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                        [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f.existsAsFile())
                {
                    audioProcessor.importReferenceCurve (f);
                    eqCanvas.repaint();
                }
            });
        }
        else if (res == 10 || res == 11 || res == 12)
        {
            const float amt = (res == 10) ? 0.50f : (res == 11) ? 0.75f : 1.0f;
            if (audioProcessor.applyEqMatch (amt))
            {
                updateUndoRedoButtons();
                refreshReadouts();
            }
        }
        else if (res == 20)
        {
            audioProcessor.clearReferenceCurve();
            eqCanvas.repaint();
        }
    });
}

void MeridiaAudioProcessorEditor::selectBand (int index)
{
    selectedBand = juce::jlimit (0, meridia::kMaxBands - 1, index);
    eqCanvas.setSelectedBand (selectedBand);
    rebindBandAttachments();
    refreshReadouts();
}

void MeridiaAudioProcessorEditor::rebindBandAttachments()
{
    freqAtt.reset();
    gainAtt.reset();
    qAtt.reset();
    threshAtt.reset();
    rangeAtt.reset();
    attAtt.reset();
    relAtt.reset();
    dynAtt.reset();
    extScAtt.reset();
    softClipAtt.reset();
    gainMatchAtt.reset();
    soloAtt.reset();
    bBypassAtt.reset();
    bPhaseAtt.reset();

    auto& ap = audioProcessor.apvts;
    const auto idFreq   = meridia::bandParamId (selectedBand, "freq");
    const auto idGain   = meridia::bandParamId (selectedBand, "gain");
    const auto idQ      = meridia::bandParamId (selectedBand, "q");
    const auto idThresh = meridia::bandParamId (selectedBand, "thresh");
    const auto idRange  = meridia::bandParamId (selectedBand, "range");
    const auto idAtt    = meridia::bandParamId (selectedBand, "att");
    const auto idRel    = meridia::bandParamId (selectedBand, "rel");

    freqAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idFreq, kFreq.slider);
    gainAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idGain, kGain.slider);
    qAtt         = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idQ, kQ.slider);
    threshAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idThresh, kThresh.slider);
    rangeAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idRange, kRange.slider);
    attAtt       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idAtt, kAttack.slider);
    relAtt       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ap, idRel, kRelease.slider);

    dynAtt       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "dyn"), dynToggle);
    extScAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "extSC"), extScToggle);
    softClipAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "softClip"), softClipToggle);
    gainMatchAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "gainMatch"), gainMatchToggle);
    soloAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "solo"), bandSoloBtn);
    bBypassAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "bypass"), bandBypassBtn);
    bPhaseAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, meridia::bandParamId (selectedBand, "phase"), bandPhaseBtn);

    attachEditableValue (kFreq, idFreq);
    attachEditableValue (kGain, idGain);
    attachEditableValue (kQ, idQ);
    attachEditableValue (kThresh, idThresh);
    attachEditableValue (kRange, idRange);
    attachEditableValue (kAttack, idAtt);
    attachEditableValue (kRelease, idRel);
}

void MeridiaAudioProcessorEditor::switchTab (BottomTab tab)
{
    activeTab = tab;
    tabBandBtn.setToggleState (tab == BottomTab::Band, juce::dontSendNotification);
    tabDynBtn.setToggleState (tab == BottomTab::Dynamics, juce::dontSendNotification);
    tabRoutingBtn.setToggleState (tab == BottomTab::Routing, juce::dontSendNotification);

    const bool isBand = (tab == BottomTab::Band);
    const bool isDyn = (tab == BottomTab::Dynamics);
    const bool isRoute = (tab == BottomTab::Routing);

    for (auto* k : { &kFreq, &kGain, &kQ })
    {
        k->slider.setVisible (isBand);
        k->nameLabel.setVisible (isBand);
        k->valueLabel.setVisible (isBand);
    }
    for (auto& b : filterTypeBtns) b.setVisible (isBand);
    slopeBox.setVisible (isBand);
    bandSoloBtn.setVisible (isBand);
    bandBypassBtn.setVisible (isBand);
    bandPhaseBtn.setVisible (isBand);

    for (auto* k : { &kThresh, &kRange, &kAttack, &kRelease })
    {
        k->slider.setVisible (isDyn);
        k->nameLabel.setVisible (isDyn);
        k->valueLabel.setVisible (isDyn);
    }
    dynToggle.setVisible (isDyn);
    extScToggle.setVisible (isDyn);
    softClipToggle.setVisible (isDyn);
    gainMatchToggle.setVisible (isDyn);
    extScLedLabel.setVisible (isDyn);
    dynGrReadout.setVisible (isDyn);

    for (auto& b : channelBtns) b.setVisible (isRoute);
    autoGainToggle.setVisible (isRoute);
    globalPhaseToggle.setVisible (isRoute);
    msOverlayToggle.setVisible (isRoute);
    analyzerBox.setVisible (isRoute);
    autoBypassToggle.setVisible (isRoute);
    abThreshSlider.setVisible (isRoute);
    abThreshValLabel.setVisible (isRoute);
    abHoldSlider.setVisible (isRoute);
    abHoldValLabel.setVisible (isRoute);
    repaint();
}

void MeridiaAudioProcessorEditor::timerCallback()
{
    if (copyFeedbackTicks > 0 && --copyFeedbackTicks == 0)
        copyBtn.setButtonText ("Copy");

    if (++cpuRefreshTick >= 4)
    {
        cpuRefreshTick = 0;
        if (audioProcessor.isAutoBypassed())
        {
            cpuLabel.setText ("SLEEP", juce::dontSendNotification);
            cpuLabel.setColour (juce::Label::textColourId, meridia::Colours::mint);
        }
        else
        {
            const float cpu = audioProcessor.getCpuPercent();
            cpuLabel.setText (juce::String (static_cast<int> (std::lround (cpu))) + "%", juce::dontSendNotification);
            const auto cpuCol = (cpu >= 85.0f) ? meridia::Colours::danger
                              : (cpu >= 60.0f) ? meridia::Colours::amber
                                               : meridia::Colours::textMuted;
            cpuLabel.setColour (juce::Label::textColourId, cpuCol);
        }
    }

    if (activeTab == BottomTab::Dynamics)
    {
        const float delta = audioProcessor.getEqEngine().getBandDynamicDeltaDb (selectedBand);
        dynGrReadout.setText ("Band " + juce::String (selectedBand + 1) + " Δ: " + meridia::formatDb (delta),
                              juce::dontSendNotification);
        const bool scConnected = audioProcessor.isExtSidechainConnected();
        extScLedLabel.setText (scConnected ? "SC: Host" : "SC: Int", juce::dontSendNotification);
        extScLedLabel.setColour (juce::Label::textColourId, scConnected ? meridia::Colours::mint : meridia::Colours::textFaint);
    }
}

void MeridiaAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float)
{
    juce::MessageManager::callAsync ([this, parameterID]
    {
        if (parameterID.endsWith ("_type"))  updateFilterTypeButtons();
        if (parameterID.endsWith ("_ch"))    updateChannelButtons();
        if (parameterID.endsWith ("_slope")) updateSlopeCombo();
    });
}

void MeridiaAudioProcessorEditor::updateABButtons()
{
    const bool isB = audioProcessor.isUsingSlotB();
    slotABtn.setToggleState (! isB, juce::dontSendNotification);
    slotBBtn.setToggleState (isB, juce::dontSendNotification);
}

void MeridiaAudioProcessorEditor::updateUndoRedoButtons()
{
    undoBtn.setEnabled (audioProcessor.canUndo());
    redoBtn.setEnabled (audioProcessor.canRedo());
    undoBtn.setTooltip ("Deshacer (" + juce::String (static_cast<int> (audioProcessor.getUndoCount())) + ") · Ctrl+Z");
    redoBtn.setTooltip ("Rehacer (" + juce::String (static_cast<int> (audioProcessor.getRedoCount())) + ") · Ctrl+Y");
}

void MeridiaAudioProcessorEditor::updateFilterTypeButtons()
{
    const int cur = static_cast<int> (std::lround (audioProcessor.apvts.getRawParameterValue (meridia::bandParamId (selectedBand, "type"))->load()));
    for (int i = 0; i < 8; ++i)
        filterTypeBtns[static_cast<size_t> (i)].setToggleState (i == cur, juce::dontSendNotification);
}

void MeridiaAudioProcessorEditor::updateChannelButtons()
{
    const int cur = static_cast<int> (std::lround (audioProcessor.apvts.getRawParameterValue (meridia::bandParamId (selectedBand, "ch"))->load()));
    for (int i = 0; i < 5; ++i)
        channelBtns[static_cast<size_t> (i)].setToggleState (i == cur, juce::dontSendNotification);
}

void MeridiaAudioProcessorEditor::updateSlopeCombo()
{
    const int cur = static_cast<int> (std::lround (audioProcessor.apvts.getRawParameterValue (meridia::bandParamId (selectedBand, "slope"))->load()));
    slopeBox.setSelectedId (cur + 1, juce::dontSendNotification);
}

void MeridiaAudioProcessorEditor::refreshReadouts()
{
    updateFilterTypeButtons();
    updateChannelButtons();
    updateSlopeCombo();
    for (auto* k : { &kFreq, &kGain, &kQ, &kThresh, &kRange, &kAttack, &kRelease })
        if (k->slider.onValueChange)
            k->slider.onValueChange();
    if (outputSlider.onValueChange)   outputSlider.onValueChange();
    if (mixSlider.onValueChange)      mixSlider.onValueChange();
    if (abThreshSlider.onValueChange) abThreshSlider.onValueChange();
    if (abHoldSlider.onValueChange)   abHoldSlider.onValueChange();
}

void MeridiaAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (meridia::Colours::bg);

    if (isExpanded)
    {
        meridia::drawFloatingCard (g, topBarBounds.toFloat(), 10.0f, true);
        meridia::drawFloatingCard (g, bottomCardBounds.toFloat(), 12.0f, true);
    }
    else
    {
        meridia::drawFloatingCard (g, bottomCardBounds.toFloat(), 10.0f, false);
    }

    const float bx = static_cast<float> (bottomCardBounds.getX());
    const float by = static_cast<float> (bottomCardBounds.getY());

    if (activeTab == BottomTab::Band)
    {
        g.setColour (meridia::Colours::textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText ("FILTER TYPE", juce::Rectangle<float> (bx + 242.0f, by + 37.0f, 120.0f, 14.0f), juce::Justification::left);
    }
}

void MeridiaAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    const int margin = isExpanded ? 16 : 18;
    const int gap = isExpanded ? 12 : 14;

    // 1) Top Bar (Normal inline or Expanded slim 44px floating bar)
    const int topY = isExpanded ? 14 : 16;
    const int topH = isExpanded ? kTopBarH : 38;
    topBarBounds = juce::Rectangle<int> (margin, topY, w - margin * 2, topH);
    const int cy = topBarBounds.getCentreY();
    const int ctrlH = 26;
    const int ctrlY = cy - ctrlH / 2;

    int x = topBarBounds.getX() + (isExpanded ? 14 : 0);
    brandPrefix.setBounds (x, cy - 8, 68, 18); x += 68;
    brandName.setBounds   (x, cy - 16, 84, 32); x += 84 + (isExpanded ? 16 : 8);

    const int presetW = isExpanded ? 174 : 116;
    prevPresetBtn.setBounds (x, ctrlY, 22, ctrlH); x += 25;
    presetNameBtn.setBounds (x, ctrlY, presetW, ctrlH); x += presetW + 3;
    nextPresetBtn.setBounds (x, ctrlY, 22, ctrlH); x += 28;

    slotABtn.setBounds (x, ctrlY, 24, ctrlH); x += 24;
    slotBBtn.setBounds (x, ctrlY, 24, ctrlH); x += 28;
    copyBtn.setBounds  (x, ctrlY, 38, ctrlH); x += 44;

    undoBtn.setBounds      (x, ctrlY, 24, ctrlH); x += 27;
    redoBtn.setBounds      (x, ctrlY, 24, ctrlH); x += 29;
    fileMenuBtn.setBounds  (x, ctrlY, 24, ctrlH); x += 27;
    matchMenuBtn.setBounds (x, ctrlY, 24, ctrlH); x += 30;

    deltaBtn.setBounds (x, ctrlY, isExpanded ? 48 : 42, ctrlH); x += (isExpanded ? 52 : 45);
    snapBtn.setBounds  (x, ctrlY, isExpanded ? 44 : 38, ctrlH); x += (isExpanded ? 48 : 41);
    const int frzW = isExpanded ? 54 : 34;
    freezeBtn.setBounds (x, ctrlY, frzW, ctrlH); x += frzW + 3;
    const int lpW = isExpanded ? 66 : 28;
    lpBtn.setBounds     (x, ctrlY, lpW, ctrlH); x += lpW + 5;
    resBox.setBounds    (x, ctrlY, isExpanded ? 72 : 66, ctrlH); x += (isExpanded ? 76 : 70);
    osBox.setBounds     (x, ctrlY, isExpanded ? 60 : 56, ctrlH);

    // Right-aligned controls
    int rx = topBarBounds.getRight() - (isExpanded ? 12 : 0);
    bypassBtn.setBounds (rx - 32, cy - 16, 32, 32); rx -= 38;
    helpBtn.setBounds   (rx - 24, ctrlY, 24, ctrlH); rx -= 28;
    expandBtn.setBounds (rx - 24, ctrlY, 24, ctrlH); rx -= 30;
    cpuLabel.setBounds  (rx - 54, ctrlY, 54, ctrlH);

    // Optional onboarding banner sitting just beneath top bar
    int dispY = topBarBounds.getBottom() + (isExpanded ? 12 : 16);
    if (onboardingBanner.isVisible())
    {
        onboardingBanner.setBounds (margin, dispY, w - margin * 2, 34);
        dispY += 42;
    }

    // 2) Bottom Card (full width in Normal, centered floating card in Expanded)
    const int botH = isExpanded ? 142 : 148;
    const int botW = isExpanded ? juce::jmin (w - margin * 2, 1040) : (w - margin * 2);
    const int botX = (w - botW) / 2;
    const int botY = h - botH - margin;
    bottomCardBounds = juce::Rectangle<int> (botX, botY, botW, botH);

    // 3) Main EQ Canvas + Right Meter Strip (~85% viewport in Expanded Mode)
    const int dispH = juce::jmax (180, botY - dispY - (isExpanded ? 12 : 16));
    const int meterW = isExpanded ? 78 : 196;
    const int eqW = w - margin * 2 - meterW - gap;
    eqCanvas.setBounds (margin, dispY, eqW, dispH);
    levelCard.setBounds (margin + eqW + gap, dispY, meterW, dispH);

    // 4) Controls inside Bottom Card (exact same logical flow in Normal & Expanded)
    auto botInner = bottomCardBounds;
    auto tabRow = botInner.removeFromTop (34).reduced (16, 6);
    tabBandBtn.setBounds (tabRow.removeFromLeft (68));
    tabRow.removeFromLeft (6);
    tabDynBtn.setBounds (tabRow.removeFromLeft (84));
    tabRow.removeFromLeft (6);
    tabRoutingBtn.setBounds (tabRow.removeFromLeft (78));

    auto rightSliders = botInner.removeFromRight (216).reduced (16, 8);
    auto outRow = rightSliders.removeFromTop (44);
    auto outHdr = outRow.removeFromTop (18);
    outputTitleLabel.setBounds (outHdr.removeFromLeft (80));
    outputValLabel.setBounds (outHdr);
    outputSlider.setBounds (outRow);

    rightSliders.removeFromTop (4);
    auto mixHdr = rightSliders.removeFromTop (18);
    mixTitleLabel.setBounds (mixHdr.removeFromLeft (80));
    mixValLabel.setBounds (mixHdr);
    mixSlider.setBounds (rightSliders.removeFromTop (24));

    auto placeKnob = [] (EditableKnob& k, juce::Rectangle<int> r)
    {
        k.valueLabel.setBounds (r.removeFromBottom (16));
        k.nameLabel.setBounds (r.removeFromBottom (15));
        k.slider.setBounds (r.reduced (2));
    };

    // Band Tab (4x2 filter type grid including Tilt & All-pass)
    auto bandArea = botInner.reduced (16, 4);
    auto kArea = bandArea.removeFromLeft (216);
    placeKnob (kFreq, kArea.removeFromLeft (72));
    placeKnob (kGain, kArea.removeFromLeft (72));
    placeKnob (kQ,    kArea.removeFromLeft (72));

    auto midArea = bandArea.withTrimmedLeft (10);
    auto typeGrid = midArea.removeFromLeft (330).withTrimmedTop (18);
    const int btnW = 78;
    const int btnH = 29;
    for (int i = 0; i < 8; ++i)
    {
        const int col = i % 4;
        const int row = i / 4;
        filterTypeBtns[static_cast<size_t> (i)].setBounds (
            typeGrid.getX() + col * (btnW + 6), typeGrid.getY() + row * (btnH + 6), btnW, btnH);
    }

    auto utilCol = midArea.withTrimmedLeft (12).withTrimmedTop (18);
    slopeBox.setBounds (utilCol.removeFromTop (28).removeFromLeft (176));
    utilCol.removeFromTop (7);
    auto miniBtns = utilCol.removeFromTop (29);
    bandSoloBtn.setBounds (miniBtns.removeFromLeft (54));
    miniBtns.removeFromLeft (5);
    bandBypassBtn.setBounds (miniBtns.removeFromLeft (60));
    miniBtns.removeFromLeft (5);
    bandPhaseBtn.setBounds (miniBtns.removeFromLeft (52));

    // Dynamics Tab
    auto dynArea = botInner.reduced (16, 4);
    placeKnob (kThresh,  dynArea.removeFromLeft (86));
    placeKnob (kRange,   dynArea.removeFromLeft (86));
    placeKnob (kAttack,  dynArea.removeFromLeft (86));
    placeKnob (kRelease, dynArea.removeFromLeft (86));

    auto dynRight = dynArea.withTrimmedLeft (16).reduced (0, 6);
    auto dRow1 = dynRight.removeFromTop (28);
    dynToggle.setBounds (dRow1.removeFromLeft (132));
    dRow1.removeFromLeft (10);
    extScToggle.setBounds (dRow1.removeFromLeft (106));
    dRow1.removeFromLeft (8);
    extScLedLabel.setBounds (dRow1.removeFromLeft (82));

    dynRight.removeFromTop (6);
    auto dRow2 = dynRight.removeFromTop (28);
    softClipToggle.setBounds (dRow2.removeFromLeft (132));
    dRow2.removeFromLeft (10);
    gainMatchToggle.setBounds (dRow2.removeFromLeft (132));

    dynRight.removeFromTop (6);
    dynGrReadout.setBounds (dynRight.removeFromTop (22));

    // Routing Tab (M/S/L/R + Global Routing + Auto-Bypass on silence)
    auto rtArea = botInner.reduced (18, 6);
    auto chRow = rtArea.removeFromTop (28);
    for (int i = 0; i < 5; ++i)
    {
        channelBtns[static_cast<size_t> (i)].setBounds (chRow.removeFromLeft (72));
        chRow.removeFromLeft (6);
    }

    rtArea.removeFromTop (8);
    auto gRow = rtArea.removeFromTop (26);
    autoGainToggle.setBounds (gRow.removeFromLeft (120));
    gRow.removeFromLeft (8);
    globalPhaseToggle.setBounds (gRow.removeFromLeft (130));
    gRow.removeFromLeft (8);
    msOverlayToggle.setBounds (gRow.removeFromLeft (122));
    gRow.removeFromLeft (8);
    analyzerBox.setBounds (gRow.removeFromLeft (142));

    rtArea.removeFromTop (8);
    auto abRow = rtArea.removeFromTop (24);
    autoBypassToggle.setBounds (abRow.removeFromLeft (128));
    abRow.removeFromLeft (8);
    abThreshValLabel.setBounds (abRow.removeFromLeft (68));
    abThreshSlider.setBounds (abRow.removeFromLeft (96));
    abRow.removeFromLeft (12);
    abHoldValLabel.setBounds (abRow.removeFromLeft (78));
    abHoldSlider.setBounds (abRow.removeFromLeft (96));
}
