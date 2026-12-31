#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets/PresetManager.h"

GridPulseAudioProcessorEditor::GridPulseAudioProcessorEditor (GridPulseAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      shapeKnob   ("SHAPE",   GridPulseParams::shape,      p.getAPVTS(), p.getMiniLabMapper(), true),
      detuneKnob  ("DETUNE",  GridPulseParams::detune,     p.getAPVTS(), p.getMiniLabMapper(), true),
      subKnob     ("SUB",     GridPulseParams::subLevel,   p.getAPVTS(), p.getMiniLabMapper(), true),
      glideKnob   ("GLIDE",   GridPulseParams::glide,      p.getAPVTS(), p.getMiniLabMapper(), true),
      punchKnob   ("PUNCH",   GridPulseParams::punch,      p.getAPVTS(), p.getMiniLabMapper(), true),
      pumpKnob    ("PUMP",    GridPulseParams::pump,       p.getAPVTS(), p.getMiniLabMapper(), true),
      cutoffKnob  ("CUTOFF",  GridPulseParams::cutoff,     p.getAPVTS(), p.getMiniLabMapper(), true),
      resoKnob    ("RESO",    GridPulseParams::resonance,  p.getAPVTS(), p.getMiniLabMapper(), false),
      envAmtKnob  ("ENV AMT", GridPulseParams::envAmt,     p.getAPVTS(), p.getMiniLabMapper(), true),
      decayKnob   ("DECAY",   GridPulseParams::decay,      p.getAPVTS(), p.getMiniLabMapper(), false),
      lowsKnob    ("LOWS",    GridPulseParams::lowGain,    p.getAPVTS(), p.getMiniLabMapper(), true),
      lowFreqKnob ("FREQ",    GridPulseParams::lowFreq,    p.getAPVTS(), p.getMiniLabMapper(), false),
      highsKnob   ("HIGHS",   GridPulseParams::highGain,   p.getAPVTS(), p.getMiniLabMapper(), true),
      highFreqKnob("FREQ",    GridPulseParams::highFreq,   p.getAPVTS(), p.getMiniLabMapper(), false),
      releaseKnob ("RELEASE", GridPulseParams::release,    p.getAPVTS(), p.getMiniLabMapper(), true),
      warmthKnob  ("WARMTH",  GridPulseParams::warmth,     p.getAPVTS(), p.getMiniLabMapper(), true),
      reverbKnob  ("REVERB",  GridPulseParams::reverbMix,  p.getAPVTS(), p.getMiniLabMapper(), true),
      delayKnob   ("DELAY",   GridPulseParams::delayMix,   p.getAPVTS(), p.getMiniLabMapper(), false),
      loCutKnob   ("LO CUT",  GridPulseParams::spaceLoCut, p.getAPVTS(), p.getMiniLabMapper(), false),
      widthKnob   ("WIDTH",   GridPulseParams::width,      p.getAPVTS(), p.getMiniLabMapper(), false),
      outputKnob  ("OUTPUT",  GridPulseParams::outputGain, p.getAPVTS(), p.getMiniLabMapper(), true)
{
    setLookAndFeel (&lnf);

    // Header buttons & preset combo
    prevPresetBtn.getProperties().set ("headerPill", true);
    nextPresetBtn.getProperties().set ("headerPill", true);
    miniLabBtn.getProperties().set ("headerPill", true);
    bypassBtn.getProperties().set ("headerPill", true);
    bypassBtn.getProperties().set ("amberToggle", true);
    bypassBtn.setClickingTogglesState (true);

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (miniLabBtn);
    addAndMakeVisible (bypassBtn);

    const auto& presets = PresetManager::getPresets();
    for (int i = 0; i < PresetManager::kNumPresets; ++i)
        presetBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);

    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx < PresetManager::kNumPresets)
        {
            processor.loadFactoryPreset (idx);
            updateToggleStatesFromParams();
            repaint();
        }
    };

    prevPresetBtn.onClick = [this]
    {
        const int prev = (processor.getCurrentProgram() + PresetManager::kNumPresets - 1) % PresetManager::kNumPresets;
        processor.loadFactoryPreset (prev);
        presetBox.setSelectedId (prev + 1, juce::dontSendNotification);
        updateToggleStatesFromParams();
        repaint();
    };

    nextPresetBtn.onClick = [this]
    {
        const int next = (processor.getCurrentProgram() + 1) % PresetManager::kNumPresets;
        processor.loadFactoryPreset (next);
        presetBox.setSelectedId (next + 1, juce::dontSendNotification);
        updateToggleStatesFromParams();
        repaint();
    };

    miniLabBtn.onClick = [this] { toggleMiniLabOverlay(); };

    bypassAttachment = std::make_unique<ButtonAttachment> (processor.getAPVTS(), GridPulseParams::bypass, bypassBtn);

    // Overlay controls
    for (auto* b : { &overlayAutoMapBtn, &overlayModeBtn, &overlayResetBtn, &overlayCloseBtn })
    {
        b->getProperties().set ("headerPill", true);
        addChildComponent (*b);
    }

    overlayAutoMapBtn.onClick = [this]
    {
        auto& ml = processor.getMiniLabMapper();
        ml.setAutoMapEnabled (! ml.isAutoMapEnabled());
        overlayAutoMapBtn.setButtonText (ml.isAutoMapEnabled() ? "AUTO-MAP: ON" : "AUTO-MAP: OFF");
        overlayAutoMapBtn.setToggleState (ml.isAutoMapEnabled(), juce::dontSendNotification);
        repaint();
    };

    overlayModeBtn.onClick = [this]
    {
        auto& ml = processor.getMiniLabMapper();
        ml.setRelativeMode (! ml.isRelativeMode());
        overlayModeBtn.setButtonText (ml.isRelativeMode() ? "MODE: REL2" : "MODE: ABS");
        overlayModeBtn.setToggleState (ml.isRelativeMode(), juce::dontSendNotification);
        repaint();
    };

    overlayResetBtn.onClick = [this]
    {
        processor.getMiniLabMapper().resetToMiniLabDefaults();
        overlayAutoMapBtn.setButtonText ("AUTO-MAP: ON");
        overlayAutoMapBtn.setToggleState (true, juce::dontSendNotification);
        overlayModeBtn.setButtonText ("MODE: ABS");
        overlayModeBtn.setToggleState (false, juce::dontSendNotification);
        repaint();
    };

    overlayCloseBtn.onClick = [this] { toggleMiniLabOverlay(); };

    // Meters
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (punchGrMeter);
    addAndMakeVisible (pumpGrMeter);

    // Pill toggles
    auto setupToggle = [this] (juce::TextButton& b, std::function<void()> onClick)
    {
        b.onClick = std::move (onClick);
        addAndMakeVisible (b);
    };

    setupToggle (engSawBtn,   [this] { setChoiceParam (GridPulseParams::engineMode, 0); });
    setupToggle (engFmBtn,    [this] { setChoiceParam (GridPulseParams::engineMode, 1); });
    setupToggle (engOrgBtn,   [this] { setChoiceParam (GridPulseParams::engineMode, 2); });
    setupToggle (uni1vBtn,    [this] { setChoiceParam (GridPulseParams::unisonMode, 0); });
    setupToggle (uni7vBtn,    [this] { setChoiceParam (GridPulseParams::unisonMode, 1); });
    setupToggle (revClubBtn,  [this] { setChoiceParam (GridPulseParams::reverbMode, 0); });
    setupToggle (revPlateBtn, [this] { setChoiceParam (GridPulseParams::reverbMode, 1); });
    setupToggle (revHallBtn,  [this] { setChoiceParam (GridPulseParams::reverbMode, 2); });

    setupToggle (atkSnapBtn, [this]
    {
        if (auto* param = processor.getAPVTS().getParameter (GridPulseParams::attack))
            param->setValueNotifyingHost (param->convertTo0to1 (4.0f));
        updateToggleStatesFromParams();
    });
    setupToggle (atkPadBtn, [this]
    {
        if (auto* param = processor.getAPVTS().getParameter (GridPulseParams::attack))
            param->setValueNotifyingHost (param->convertTo0to1 (280.0f));
        updateToggleStatesFromParams();
    });

    // Attach all rotary knobs
    auto bindKnob = [this] (HardwareKnob& k, const char* id)
    {
        addAndMakeVisible (k);
        allKnobs.push_back (&k);
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.getAPVTS(), id, k));
    };

    bindKnob (shapeKnob,    GridPulseParams::shape);
    bindKnob (detuneKnob,   GridPulseParams::detune);
    bindKnob (subKnob,      GridPulseParams::subLevel);
    bindKnob (glideKnob,    GridPulseParams::glide);
    bindKnob (punchKnob,    GridPulseParams::punch);
    bindKnob (pumpKnob,     GridPulseParams::pump);
    bindKnob (cutoffKnob,   GridPulseParams::cutoff);
    bindKnob (resoKnob,     GridPulseParams::resonance);
    bindKnob (envAmtKnob,   GridPulseParams::envAmt);
    bindKnob (decayKnob,    GridPulseParams::decay);
    bindKnob (lowsKnob,     GridPulseParams::lowGain);
    bindKnob (lowFreqKnob,  GridPulseParams::lowFreq);
    bindKnob (highsKnob,    GridPulseParams::highGain);
    bindKnob (highFreqKnob, GridPulseParams::highFreq);
    bindKnob (releaseKnob,  GridPulseParams::release);
    bindKnob (warmthKnob,   GridPulseParams::warmth);
    bindKnob (reverbKnob,   GridPulseParams::reverbMix);
    bindKnob (delayKnob,    GridPulseParams::delayMix);
    bindKnob (loCutKnob,    GridPulseParams::spaceLoCut);
    bindKnob (widthKnob,    GridPulseParams::width);
    bindKnob (outputKnob,   GridPulseParams::outputGain);

    updateToggleStatesFromParams();

    setResizable (true, true);
    setResizeLimits (820, 560, 1500, 1020);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (940.0 / 640.0);

    setSize (940, 640);
    startTimerHz (30);
}

GridPulseAudioProcessorEditor::~GridPulseAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void GridPulseAudioProcessorEditor::setChoiceParam (const char* paramID, int choiceIndex)
{
    if (auto* param = processor.getAPVTS().getParameter (paramID))
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (choiceIndex)));
    updateToggleStatesFromParams();
}

void GridPulseAudioProcessorEditor::toggleMiniLabOverlay()
{
    miniLabOverlayVisible = ! miniLabOverlayVisible;
    miniLabBtn.setToggleState (miniLabOverlayVisible, juce::dontSendNotification);

    auto& ml = processor.getMiniLabMapper();
    overlayAutoMapBtn.setButtonText (ml.isAutoMapEnabled() ? "AUTO-MAP: ON" : "AUTO-MAP: OFF");
    overlayAutoMapBtn.setToggleState (ml.isAutoMapEnabled(), juce::dontSendNotification);
    overlayModeBtn.setButtonText (ml.isRelativeMode() ? "MODE: REL2" : "MODE: ABS");
    overlayModeBtn.setToggleState (ml.isRelativeMode(), juce::dontSendNotification);

    overlayAutoMapBtn.setVisible (miniLabOverlayVisible);
    overlayModeBtn.setVisible (miniLabOverlayVisible);
    overlayResetBtn.setVisible (miniLabOverlayVisible);
    overlayCloseBtn.setVisible (miniLabOverlayVisible);

    repaint();
}

void GridPulseAudioProcessorEditor::updateToggleStatesFromParams()
{
    auto readRaw = [this] (const char* id) -> float
    {
        if (auto* ptr = processor.getAPVTS().getRawParameterValue (id))
            return ptr->load (std::memory_order_relaxed);
        return 0.0f;
    };

    const int eng = juce::roundToInt (readRaw (GridPulseParams::engineMode));
    engSawBtn.setToggleState (eng == 0, juce::dontSendNotification);
    engFmBtn.setToggleState  (eng == 1, juce::dontSendNotification);
    engOrgBtn.setToggleState (eng == 2, juce::dontSendNotification);

    const int uni = juce::roundToInt (readRaw (GridPulseParams::unisonMode));
    uni1vBtn.setToggleState (uni == 0, juce::dontSendNotification);
    uni7vBtn.setToggleState (uni == 1, juce::dontSendNotification);

    const float atkMs = readRaw (GridPulseParams::attack);
    atkSnapBtn.setToggleState (atkMs < 60.0f, juce::dontSendNotification);
    atkPadBtn.setToggleState  (atkMs >= 60.0f, juce::dontSendNotification);

    const int rev = juce::roundToInt (readRaw (GridPulseParams::reverbMode));
    revClubBtn.setToggleState  (rev == 0, juce::dontSendNotification);
    revPlateBtn.setToggleState (rev == 1, juce::dontSendNotification);
    revHallBtn.setToggleState  (rev == 2, juce::dontSendNotification);

    subLockLedOn = (readRaw (GridPulseParams::subLevel) > 5.0f);
}

void GridPulseAudioProcessorEditor::timerCallback()
{
    inMeter.setLevels (processor.getPrePeakL(), processor.getPrePeakR());
    outMeter.setLevels (processor.getPostPeakL(), processor.getPostPeakR());
    punchGrMeter.setGainReductionDb (processor.getPunchGrDb());
    pumpGrMeter.setGainReductionDb (processor.getPumpGrDb());

    updateToggleStatesFromParams();

    const int learnIdx = processor.getMiniLabMapper().getLearningParamIndex();
    for (auto* k : allKnobs)
        k->setLearningVisual (learnIdx >= 0 && k->getParamIndex() == learnIdx);

    const bool nowCcFlash = (juce::Time::currentTimeMillis() - processor.getMiniLabMapper().getLastCcActivityMs()) < 450;
    miniLabBtn.getProperties().set ("pulseCyan", nowCcFlash);
    miniLabBtn.repaint();

    const bool nowActive = (processor.getActiveVoices() > 0);
    const bool nowLimiting = processor.isLimiting();
    const float nowBpm = processor.getCurrentBpm();

    if (nowActive != activeLedOn || nowLimiting != limitingLedOn
        || nowCcFlash != ccFlashOn || std::abs (nowBpm - displayedBpm) > 0.2f || learnIdx >= 0)
    {
        activeLedOn = nowActive;
        limitingLedOn = nowLimiting;
        ccFlashOn = nowCcFlash;
        displayedBpm = nowBpm;
        repaint();
    }

    const int currentProg = processor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != currentProg)
        presetBox.setSelectedId (currentProg, juce::dontSendNotification);
}

void GridPulseAudioProcessorEditor::rebuildBrushedBackground (int width, int height)
{
    if (width <= 0 || height <= 0)
        return;

    brushedBg = juce::Image (juce::Image::RGB, width, height, true);
    juce::Graphics bg (brushedBg);

    // Outer gunmetal bezel frame
    juce::ColourGradient bezelGrad (GridPulsePalette::bezelMid, 0.0f, 0.0f,
                                    GridPulsePalette::bezelOuter, 0.0f, static_cast<float> (height), false);
    bg.setGradientFill (bezelGrad);
    bg.fillAll();

    // Top/left crisp metallic specular edge
    bg.setColour (GridPulsePalette::bezelHighlight.withAlpha (0.85f));
    bg.drawRoundedRectangle (1.5f, 1.5f, static_cast<float> (width) - 3.0f, static_cast<float> (height) - 3.0f, 10.0f, 1.5f);

    // Dark recessed rack edge channel
    auto face = juce::Rectangle<float> (14.0f, 14.0f, static_cast<float> (width) - 28.0f, static_cast<float> (height) - 28.0f);
    bg.setColour (juce::Colour (0xff060c10));
    bg.fillRoundedRectangle (face.expanded (2.5f), 9.0f);

    // Inner oceanic slate-teal faceplate gradient
    juce::ColourGradient plateGrad (GridPulsePalette::panelTop, face.getCentreX(), face.getY(),
                                    GridPulsePalette::panelBottom, face.getCentreX(), face.getBottom(), false);
    plateGrad.addColour (0.45, GridPulsePalette::panelMid);
    bg.setGradientFill (plateGrad);
    bg.fillRoundedRectangle (face, 7.0f);

    // Subtle procedural horizontal brushed-metal texture
    bg.saveState();
    juce::Path clip;
    clip.addRoundedRectangle (face, 7.0f);
    bg.reduceClipRegion (clip);

    juce::Random rng (1337);
    for (int y = static_cast<int> (face.getY()); y < static_cast<int> (face.getBottom()); y += 2)
    {
        const float alpha = rng.nextFloat() * 0.032f;
        bg.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (alpha));
        bg.fillRect (face.getX(), static_cast<float> (y), face.getWidth(), 1.0f);
    }

    // Gentle radial vignette glow behind center panel
    juce::ColourGradient glow (juce::Colour (0x1c65b8cf), face.getCentreX(), face.getY() + face.getHeight() * 0.35f,
                               juce::Colour (0x00000000), face.getCentreX(), face.getY() + face.getHeight() * 0.95f, true);
    bg.setGradientFill (glow);
    bg.fillRect (face);
    bg.restoreState();

    // Inner faceplate chamfer border
    bg.setColour (GridPulsePalette::borderSteel.withAlpha (0.7f));
    bg.drawRoundedRectangle (face, 7.0f, 1.2f);

    // 4 realistic corner rack screws
    GridPulseLookAndFeel::drawRackScrew (bg, 22.0f, 22.0f, 7.2f);
    GridPulseLookAndFeel::drawRackScrew (bg, static_cast<float> (width) - 22.0f, 22.0f, 7.2f);
    GridPulseLookAndFeel::drawRackScrew (bg, 22.0f, static_cast<float> (height) - 22.0f, 7.2f);
    GridPulseLookAndFeel::drawRackScrew (bg, static_cast<float> (width) - 22.0f, static_cast<float> (height) - 22.0f, 7.2f);
}

void GridPulseAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    rebuildBrushedBackground (w, h);

    faceplateRect = juce::Rectangle<float> (14.0f, 14.0f, static_cast<float> (w) - 28.0f, static_cast<float> (h) - 28.0f);
    auto inner = faceplateRect.reduced (20.0f, 14.0f);

    // ---- HEADER ----
    auto header = inner.removeFromTop (44.0f);
    const float presetW = 248.0f;
    const float navBtnW = 26.0f;
    const float pillH = 26.0f;
    const float btnY = header.getCentreY() - pillH * 0.5f;

    bypassBtn.setBounds (juce::Rectangle<float> (header.getRight() - 80.0f, btnY, 80.0f, pillH).toNearestInt());
    miniLabBtn.setBounds (juce::Rectangle<float> (header.getRight() - 168.0f, btnY, 80.0f, pillH).toNearestInt());
    nextPresetBtn.setBounds (juce::Rectangle<float> (header.getRight() - 208.0f, btnY, navBtnW, pillH).toNearestInt());
    presetBox.setBounds (juce::Rectangle<float> (header.getRight() - 214.0f - presetW, btnY, presetW, pillH).toNearestInt());
    prevPresetBtn.setBounds (juce::Rectangle<float> (header.getRight() - 220.0f - presetW - navBtnW, btnY, navBtnW, pillH).toNearestInt());

    inner.removeFromTop (10.0f);

    // ---- FOOTER ----
    auto footer = inner.removeFromBottom (26.0f);
    footerLeftPill = juce::Rectangle<float> (footer.getX(), footer.getCentreY() - 11.0f, 152.0f, 22.0f);
    footerRightPill = juce::Rectangle<float> (footer.getRight() - 168.0f, footer.getCentreY() - 11.0f, 168.0f, 22.0f);
    inner.removeFromBottom (10.0f);

    // ---- FLANKING STEREO METERS ----
    const float meterW = 44.0f;
    auto leftMeterArea = inner.removeFromLeft (meterW);
    auto rightMeterArea = inner.removeFromRight (meterW);
    inMeter.setBounds (leftMeterArea.toNearestInt());
    outMeter.setBounds (rightMeterArea.toNearestInt());

    inner.reduce (14.0f, 0.0f);

    // ---- 3-ROW MODULAR GRID ----
    const float rowGap = 16.0f;
    const float availH = inner.getHeight() - rowGap * 2.0f;
    const float row1H = availH * 0.355f;
    const float row2H = availH * 0.315f;
    const float row3H = availH - row1H - row2H;

    auto row1 = inner.removeFromTop (row1H);
    inner.removeFromTop (rowGap);
    auto row2 = inner.removeFromTop (row2H);
    inner.removeFromTop (rowGap);
    auto row3 = inner.removeFromTop (row3H);

    // Row 1: OSC ENGINE (62%) + DYNAMICS (38%)
    const float colGap = 12.0f;
    oscBox = row1.removeFromLeft ((row1.getWidth() - colGap) * 0.625f);
    row1.removeFromLeft (colGap);
    dynBox = row1;

    // Layout OSC ENGINE (4 columns)
    {
        auto oscInner = oscBox.reduced (8.0f, 14.0f);
        const float cw = oscInner.getWidth() / 4.0f;

        // Col 1: SHAPE + SAW | FM | ORG
        auto c0 = oscInner.removeFromLeft (cw).reduced (4.0f, 0.0f);
        shapeKnob.setBounds (c0.removeFromTop (c0.getHeight() * 0.65f).toNearestInt());
        auto modeRow = c0.removeFromTop (22.0f);
        const float bw = (modeRow.getWidth() - 6.0f) / 3.0f;
        engSawBtn.setBounds (modeRow.removeFromLeft (bw).toNearestInt());
        modeRow.removeFromLeft (3.0f);
        engFmBtn.setBounds (modeRow.removeFromLeft (bw).toNearestInt());
        modeRow.removeFromLeft (3.0f);
        engOrgBtn.setBounds (modeRow.toNearestInt());

        // Col 2: DETUNE + 1V | 7V
        auto c1 = oscInner.removeFromLeft (cw).reduced (4.0f, 0.0f);
        detuneKnob.setBounds (c1.removeFromTop (c1.getHeight() * 0.65f).toNearestInt());
        auto uniRow = c1.removeFromTop (22.0f).reduced (8.0f, 0.0f);
        const float uw = (uniRow.getWidth() - 4.0f) / 2.0f;
        uni1vBtn.setBounds (uniRow.removeFromLeft (uw).toNearestInt());
        uniRow.removeFromLeft (4.0f);
        uni7vBtn.setBounds (uniRow.toNearestInt());

        // Col 3: SUB
        auto c2 = oscInner.removeFromLeft (cw).reduced (4.0f, 0.0f);
        subKnob.setBounds (c2.removeFromTop (c2.getHeight() * 0.65f).toNearestInt());

        // Col 4: GLIDE
        auto c3 = oscInner.reduced (4.0f, 0.0f);
        glideKnob.setBounds (c3.removeFromTop (c3.getHeight() * 0.65f).toNearestInt());
    }

    // Layout DYNAMICS (2 columns: PUNCH + PUMP)
    {
        auto dynInner = dynBox.reduced (10.0f, 12.0f);
        const float cw = dynInner.getWidth() * 0.5f;

        auto d0 = dynInner.removeFromLeft (cw).reduced (8.0f, 0.0f);
        punchKnob.setBounds (d0.removeFromTop (d0.getHeight() * 0.62f).toNearestInt());
        d0.removeFromTop (19.0f); // clean gap for TRANSIENT SNAP caption
        punchGrMeter.setBounds (d0.removeFromBottom (27.0f).toNearestInt());

        auto d1 = dynInner.reduced (8.0f, 0.0f);
        pumpKnob.setBounds (d1.removeFromTop (d1.getHeight() * 0.62f).toNearestInt());
        d1.removeFromTop (19.0f); // clean gap for 1/4 CLUB SIDECHAIN caption
        pumpGrMeter.setBounds (d1.removeFromBottom (27.0f).toNearestInt());
    }

    // Row 2: FILTER & TONE (4 columns: large knob + paired small knob)
    filterBox = row2;
    {
        auto fInner = filterBox.reduced (8.0f, 14.0f);
        const float cw = fInner.getWidth() / 4.0f;

        auto layoutPair = [] (juce::Rectangle<float> col, HardwareKnob& big, HardwareKnob& small)
        {
            col.reduce (6.0f, 0.0f);
            auto body = col.removeFromTop (col.getHeight() - 16.0f);
            auto bigArea = body.removeFromLeft (body.getWidth() * 0.60f);
            big.setBounds (bigArea.reduced (0.0f, 2.0f).toNearestInt());
            auto smallArea = body.withSizeKeepingCentre (body.getWidth() * 0.92f, body.getHeight() * 0.72f);
            smallArea.setY (body.getY() + 14.0f);
            small.setBounds (smallArea.toNearestInt());
        };

        layoutPair (fInner.removeFromLeft (cw), cutoffKnob, resoKnob);
        layoutPair (fInner.removeFromLeft (cw), envAmtKnob, decayKnob);
        layoutPair (fInner.removeFromLeft (cw), lowsKnob, lowFreqKnob);
        layoutPair (fInner, highsKnob, highFreqKnob);
    }

    // Row 3: AMP ENV (16%) + WARMTH (16%) + SPACE (50%) + OUTPUT (18%)
    {
        const float totalW = row3.getWidth() - colGap * 3.0f;
        ampBox = row3.removeFromLeft (totalW * 0.16f);
        row3.removeFromLeft (colGap);
        warmBox = row3.removeFromLeft (totalW * 0.16f);
        row3.removeFromLeft (colGap);
        spaceBox = row3.removeFromLeft (totalW * 0.50f);
        row3.removeFromLeft (colGap);
        outBox = row3;

        // AMP ENV
        auto aInner = ampBox.reduced (8.0f, 14.0f);
        releaseKnob.setBounds (aInner.removeFromTop (aInner.getHeight() * 0.72f).toNearestInt());
        auto atkRow = aInner.removeFromTop (21.0f);
        const float abw = (atkRow.getWidth() - 4.0f) * 0.5f;
        atkSnapBtn.setBounds (atkRow.removeFromLeft (abw).toNearestInt());
        atkRow.removeFromLeft (4.0f);
        atkPadBtn.setBounds (atkRow.toNearestInt());

        // WARMTH
        auto wInner = warmBox.reduced (8.0f, 14.0f);
        warmthKnob.setBounds (wInner.removeFromTop (wInner.getHeight() * 0.76f).toNearestInt());

        // SPACE
        auto sInner = spaceBox.reduced (10.0f, 14.0f);
        auto revCol = sInner.removeFromLeft (sInner.getWidth() * 0.25f);
        reverbKnob.setBounds (revCol.reduced (0.0f, 2.0f).toNearestInt());

        sInner.removeFromLeft (6.0f);
        auto modeCol = sInner.removeFromLeft (56.0f).withSizeKeepingCentre (52.0f, 68.0f);
        const float mh = 19.0f;
        revClubBtn.setBounds (modeCol.removeFromTop (mh).toNearestInt());
        modeCol.removeFromTop (5.0f);
        revPlateBtn.setBounds (modeCol.removeFromTop (mh).toNearestInt());
        modeCol.removeFromTop (5.0f);
        revHallBtn.setBounds (modeCol.removeFromTop (mh).toNearestInt());

        sInner.removeFromLeft (8.0f);
        auto smallRow = sInner.removeFromTop (sInner.getHeight() * 0.70f);
        const float sw = smallRow.getWidth() / 3.0f;
        delayKnob.setBounds (smallRow.removeFromLeft (sw).reduced (2.0f, 4.0f).toNearestInt());
        loCutKnob.setBounds (smallRow.removeFromLeft (sw).reduced (2.0f, 4.0f).toNearestInt());
        widthKnob.setBounds (smallRow.reduced (2.0f, 4.0f).toNearestInt());

        // OUTPUT
        auto oInner = outBox.reduced (8.0f, 14.0f);
        outputKnob.setBounds (oInner.removeFromTop (oInner.getHeight() * 0.76f).toNearestInt());
    }

    // MiniLab 3 overlay panel layout
    overlayPanelRect = faceplateRect.withSizeKeepingCentre (580.0f, 390.0f);
    auto ovBtns = overlayPanelRect.reduced (20.0f, 16.0f).removeFromBottom (28.0f);
    overlayAutoMapBtn.setBounds (ovBtns.removeFromLeft (128.0f).toNearestInt());
    ovBtns.removeFromLeft (8.0f);
    overlayModeBtn.setBounds (ovBtns.removeFromLeft (106.0f).toNearestInt());
    ovBtns.removeFromLeft (8.0f);
    overlayResetBtn.setBounds (ovBtns.removeFromLeft (130.0f).toNearestInt());
    overlayCloseBtn.setBounds (ovBtns.removeFromRight (88.0f).toNearestInt());
}

void GridPulseAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (brushedBg.isValid())
        g.drawImageAt (brushedBg, 0, 0);

    // ---- HEADER WORDMARK ----
    auto titleRect = juce::Rectangle<float> (36.0f, 26.0f, 162.0f, 36.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (21.5f, true).withExtraKerningFactor (0.14f));
    g.setColour (GridPulsePalette::textPrimary);
    g.drawFittedText ("GRID PULSE", titleRect.toNearestInt(), juce::Justification::centredLeft, 1);

    auto subRect = juce::Rectangle<float> (206.0f, 29.0f, 165.0f, 30.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (8.3f, true).withExtraKerningFactor (0.08f));
    g.setColour (GridPulsePalette::textMuted);
    g.drawFittedText (juce::String::fromUTF8 ("CLUB SYNTH + RACK\nZERO LATENCY  \xC2\xB7  MINILAB 3"),
                      subRect.toNearestInt(), juce::Justification::centredLeft, 2);

    // Subtle header divider rule
    g.setColour (GridPulsePalette::borderSubtle.withAlpha (0.65f));
    g.fillRect (faceplateRect.getX() + 18.0f, 68.0f, faceplateRect.getWidth() - 36.0f, 1.0f);

    // ---- SECTION BOXES ----
    GridPulseLookAndFeel::drawSectionBox (g, oscBox,    "OSC ENGINE");
    GridPulseLookAndFeel::drawSectionBox (g, dynBox,    "DYNAMICS");
    GridPulseLookAndFeel::drawSectionBox (g, filterBox, "FILTER & TONE");
    GridPulseLookAndFeel::drawSectionBox (g, ampBox,    "AMP ENV");
    GridPulseLookAndFeel::drawSectionBox (g, warmBox,   "WARMTH");
    GridPulseLookAndFeel::drawSectionBox (g, spaceBox,  "SPACE");
    GridPulseLookAndFeel::drawSectionBox (g, outBox,    "OUTPUT");

    // Vertical column dividers inside multi-column panels
    g.setColour (GridPulsePalette::dividerLine.withAlpha (0.85f));
    for (int i = 1; i < 4; ++i)
    {
        const float x = oscBox.getX() + oscBox.getWidth() * (static_cast<float> (i) / 4.0f);
        g.drawVerticalLine (juce::roundToInt (x), oscBox.getY() + 18.0f, oscBox.getBottom() - 14.0f);
    }
    for (int i = 1; i < 4; ++i)
    {
        const float x = filterBox.getX() + filterBox.getWidth() * (static_cast<float> (i) / 4.0f);
        g.drawVerticalLine (juce::roundToInt (x), filterBox.getY() + 18.0f, filterBox.getBottom() - 14.0f);
    }
    g.drawVerticalLine (juce::roundToInt (dynBox.getCentreX()), dynBox.getY() + 18.0f, dynBox.getBottom() - 14.0f);

    // ---- STATUS LEDS & MICRO-CAPTIONS ----
    auto drawLedCaption = [&g] (float cx, float cy, const juce::String& text, bool active, juce::Colour col)
    {
        auto font = GridPulseLookAndFeel::makeFont (8.2f, true).withExtraKerningFactor (0.08f);
        g.setFont (font);
        const float tw = juce::GlyphArrangement::getStringWidth (font, text);
        const float totalW = tw + 13.0f;
        const float startX = cx - totalW * 0.5f;
        GridPulseLookAndFeel::drawLedDot (g, startX + 3.5f, cy, 3.2f, active, col);
        g.setColour (active ? GridPulsePalette::textPrimary : GridPulsePalette::textMuted);
        g.drawText (text, juce::Rectangle<float> (startX + 11.0f, cy - 7.0f, tw + 4.0f, 14.0f),
                    juce::Justification::centredLeft, false);
    };

    // Row 1 captions & LEDs (aligned cleanly along bottom rail)
    const float oscColW = (oscBox.getWidth() - 16.0f) / 4.0f;
    const float oscLedY = oscBox.getBottom() - 18.0f;
    drawLedCaption (oscBox.getX() + 8.0f + oscColW * 0.5f, oscLedY, "ACTIVE", activeLedOn, GridPulsePalette::accentAmber);
    drawLedCaption (oscBox.getX() + 8.0f + oscColW * 2.5f, oscLedY, "SUB LOCK", subLockLedOn, GridPulsePalette::accentAmber);

    g.setFont (GridPulseLookAndFeel::makeFont (8.0f, true).withExtraKerningFactor (0.08f));
    g.setColour (GridPulsePalette::textMuted);
    g.drawFittedText ("MONO SLIDE", juce::Rectangle<float> (oscBox.getX() + 8.0f + oscColW * 3.0f, oscLedY - 7.0f, oscColW, 14.0f).toNearestInt(),
                      juce::Justification::centred, 1);

    // DYNAMICS captions positioned cleanly ABOVE horizontal GR meters (zero overlap)
    const float dynHalf = (dynBox.getWidth() - 20.0f) * 0.5f;
    const float dynCapY = static_cast<float> (punchGrMeter.getY()) - 18.0f;
    g.drawFittedText ("TRANSIENT SNAP", juce::Rectangle<float> (dynBox.getX() + 10.0f, dynCapY, dynHalf, 13.0f).toNearestInt(),
                      juce::Justification::centred, 1);
    g.drawFittedText ("1/4 CLUB SIDECHAIN", juce::Rectangle<float> (dynBox.getX() + 10.0f + dynHalf, dynCapY, dynHalf, 13.0f).toNearestInt(),
                      juce::Justification::centred, 1);

    // Row 2 micro-captions
    const float fColW = (filterBox.getWidth() - 16.0f) / 4.0f;
    const char* fCaps[4] = { "24DB LADDER LP", "PLUCK ENVELOPE", "CLUB SUB WEIGHT", "SILK AIR EQ" };
    for (int i = 0; i < 4; ++i)
    {
        g.drawFittedText (fCaps[i],
                          juce::Rectangle<float> (filterBox.getX() + 8.0f + fColW * static_cast<float> (i),
                                                  filterBox.getBottom() - 23.0f, fColW, 14.0f).toNearestInt(),
                          juce::Justification::centred, 1);
    }

    // Row 3 captions & LEDs
    g.drawFittedText ("ANALOG DRIVE",
                      juce::Rectangle<float> (warmBox.getX(), warmBox.getBottom() - 26.0f, warmBox.getWidth(), 14.0f).toNearestInt(),
                      juce::Justification::centred, 1);

    const double delaySec = 0.75 * 60.0 / std::max (60.0, static_cast<double> (displayedBpm));
    const juce::String tempoLine = "1/8D = " + juce::String (delaySec, 2) + " S  @  " + juce::String (juce::roundToInt (displayedBpm)) + " BPM";
    g.setFont (GridPulseLookAndFeel::makeFont (9.2f, true).withExtraKerningFactor (0.06f));
    g.setColour (GridPulsePalette::textLabel.withAlpha (0.88f));
    g.drawFittedText (tempoLine,
                      juce::Rectangle<float> (spaceBox.getX() + spaceBox.getWidth() * 0.36f, spaceBox.getBottom() - 26.0f,
                                              spaceBox.getWidth() * 0.60f, 16.0f).toNearestInt(),
                      juce::Justification::centred, 1);

    drawLedCaption (outBox.getCentreX(), outBox.getBottom() - 20.0f, "LIMITING", limitingLedOn, GridPulsePalette::accentAmber);

    // ---- FOOTER BAR ----
    GridPulseLookAndFeel::drawPillPanel (g, footerLeftPill);
    g.setFont (GridPulseLookAndFeel::makeFont (8.6f, true).withExtraKerningFactor (0.08f));
    g.setColour (GridPulsePalette::textLabel);
    g.drawFittedText ("LATENCY 0 SAMPLES", footerLeftPill.toNearestInt(), juce::Justification::centred, 1);

    const int learnIdx = processor.getMiniLabMapper().getLearningParamIndex();
    const bool isLearning = (learnIdx >= 0);
    GridPulseLookAndFeel::drawPillPanel (g, footerRightPill, ccFlashOn && ! isLearning, isLearning);

    juce::String statusText = "MINILAB 3 READY";
    if (isLearning && learnIdx < GridPulseParams::kNumParameters)
        statusText = "LEARN: MOVE KNOB...";
    else if (ccFlashOn)
        statusText = "CC " + juce::String (processor.getMiniLabMapper().getLastCcNumber()) + " LINKED";

    g.setColour (isLearning ? GridPulsePalette::accentAmber : (ccFlashOn ? GridPulsePalette::accentIce : GridPulsePalette::textLabel));
    g.drawFittedText (statusText, footerRightPill.toNearestInt(), juce::Justification::centred, 1);

    g.setFont (GridPulseLookAndFeel::makeFont (8.0f, true).withExtraKerningFactor (0.08f));
    g.setColour (GridPulsePalette::textDim.withAlpha (0.95f));
    auto hintsRect = juce::Rectangle<float> (footerLeftPill.getRight() + 8.0f, footerLeftPill.getY(),
                                             footerRightPill.getX() - footerLeftPill.getRight() - 16.0f,
                                             footerLeftPill.getHeight());
    g.drawFittedText ("DOUBLE-CLICK = RESET    SHIFT-DRAG = FINE    RIGHT-CLICK = MIDI LEARN    DRAG CORNER = RESIZE",
                      hintsRect.toNearestInt(), juce::Justification::centred, 1);

    // ---- OPTIONAL MINILAB 3 OVERLAY ----
    if (miniLabOverlayVisible)
        drawMiniLabOverlay (g);
}

void GridPulseAudioProcessorEditor::drawMiniLabOverlay (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xb0040c11));
    g.fillRoundedRectangle (faceplateRect, 7.0f);

    juce::ColourGradient grad (juce::Colour (0xff152e3a), overlayPanelRect.getX(), overlayPanelRect.getY(),
                               juce::Colour (0xff0b1a23), overlayPanelRect.getX(), overlayPanelRect.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (overlayPanelRect, 8.0f);
    g.setColour (GridPulsePalette::accentIce.withAlpha (0.75f));
    g.drawRoundedRectangle (overlayPanelRect, 8.0f, 1.3f);

    auto inner = overlayPanelRect.reduced (20.0f, 16.0f);
    auto hdr = inner.removeFromTop (28.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (13.0f, true).withExtraKerningFactor (0.12f));
    g.setColour (GridPulsePalette::textPrimary);
    g.drawFittedText (juce::String::fromUTF8 ("ARTURIA MINILAB 3  \xC2\xB7  AUTO-MAP & FL STUDIO INTEGRATION"), hdr.toNearestInt(), juce::Justification::centredLeft, 1);

    auto sub = inner.removeFromTop (20.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (10.0f, false));
    g.setColour (GridPulsePalette::textMuted);
    g.drawFittedText ("Works out-of-the-box in both Arturia/User Mode and FL Studio DAW Mode (Shift + Pad 3).",
                      sub.toNearestInt(), juce::Justification::centredLeft, 1);

    inner.removeFromTop (8.0f);
    g.setColour (GridPulsePalette::borderSubtle);
    g.drawHorizontalLine (juce::roundToInt (inner.getY()), inner.getX(), inner.getRight());
    inner.removeFromTop (10.0f);

    // Table header
    auto rowArea = inner.removeFromTop (230.0f);
    const float colW = rowArea.getWidth() * 0.5f;

    for (int i = 0; i < GridPulseParams::kNumMiniLabControls; ++i)
    {
        const int col = (i < 6) ? 0 : 1;
        const int row = i % 6;
        auto cell = juce::Rectangle<float> (rowArea.getX() + col * colW + (col ? 10.0f : 0.0f),
                                            rowArea.getY() + static_cast<float> (row) * 34.0f,
                                            colW - 10.0f, 28.0f);

        g.setColour (juce::Colour (0x660b161d));
        g.fillRoundedRectangle (cell, 4.0f);
        g.setColour (GridPulsePalette::borderSubtle.withAlpha (0.6f));
        g.drawRoundedRectangle (cell, 4.0f, 0.8f);

        g.setFont (GridPulseLookAndFeel::makeFont (10.0f, true));
        g.setColour (GridPulsePalette::accentIce);
        g.drawFittedText (GridPulseParams::kMiniLabLabels[static_cast<size_t> (i)],
                          cell.reduced (8.0f, 0.0f).withWidth (58.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1);

        g.setColour (GridPulsePalette::textPrimary);
        g.drawFittedText (GridPulseParams::kMiniLabParamNames[static_cast<size_t> (i)],
                          cell.reduced (68.0f, 0.0f).withWidth (90.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1);

        const juce::String ccInfo = "Art " + juce::String (GridPulseParams::kArturiaCCs[static_cast<size_t> (i)])
                                  + " / DAW " + juce::String (GridPulseParams::kDawCCs[static_cast<size_t> (i)]);
        g.setFont (GridPulseLookAndFeel::makeFont (9.4f, false));
        g.setColour (GridPulsePalette::textMuted);
        g.drawFittedText (ccInfo, cell.reduced (8.0f, 0.0f).toNearestInt(), juce::Justification::centredRight, 1);
    }

    auto tip = inner.removeFromTop (24.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (9.6f, false));
    g.setColour (GridPulsePalette::textLabel);
    g.drawFittedText ("Tip: Right-click any knob on the faceplate to MIDI Learn custom CCs, or run flstudio/patch_minilab3_flstudio.ps1.",
                      tip.toNearestInt(), juce::Justification::centredLeft, 1);
}
