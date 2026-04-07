#include "PluginEditor.h"

//==============================================================================
// StemForgeLookAndFeel
//==============================================================================
StemForgeLookAndFeel::StemForgeLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, knobColour);
    setColour (juce::Slider::rotarySliderOutlineColourId, panelColour);
    setColour (juce::Slider::thumbColourId, knobColour);
    setColour (juce::Label::textColourId, textColour);
    setColour (juce::ComboBox::backgroundColourId, panelColour);
    setColour (juce::ComboBox::textColourId, textColour);
    setColour (juce::ComboBox::outlineColourId, knobColour.withAlpha (0.5f));
    setColour (juce::TabbedButtonBar::tabOutlineColourId, panelColour);
    setColour (juce::TabbedComponent::outlineColourId, panelColour);
    setColour (juce::PopupMenu::backgroundColourId, panelColour);
    setColour (juce::PopupMenu::textColourId, textColour);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, knobColour);
}

void StemForgeLookAndFeel::updateFromSkin (const SkinLoader& skin)
{
    knobColour   = skin.getKnobColour();
    sliderColour = skin.getSliderColour();
    textColour   = skin.getTextColour();
    panelColour  = skin.getPanelColour();
    accentColour = skin.getAccentColour();
    knobImage    = skin.getKnobImage();

    setColour (juce::Slider::rotarySliderFillColourId, knobColour);
    setColour (juce::Slider::rotarySliderOutlineColourId, panelColour);
    setColour (juce::Slider::thumbColourId, knobColour);
    setColour (juce::Label::textColourId, textColour);
    setColour (juce::ComboBox::backgroundColourId, panelColour);
    setColour (juce::ComboBox::textColourId, textColour);
    setColour (juce::ComboBox::outlineColourId, knobColour.withAlpha (0.5f));
    setColour (juce::PopupMenu::backgroundColourId, panelColour);
    setColour (juce::PopupMenu::textColourId, textColour);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, knobColour);
}

void StemForgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centreX = bounds.getCentreX();
    auto centreY = bounds.getCentreY();
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Value arc (always drawn)
    g.setColour (panelColour.brighter (0.1f));
    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.strokePath (bgArc, juce::PathStrokeType (3.0f));

    g.setColour (knobColour);
    juce::Path valueArc;
    valueArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.strokePath (valueArc, juce::PathStrokeType (3.0f));

    if (knobImage.isValid())
    {
        // Draw knob image rotated by the current angle
        auto imgSize = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.85f;
        auto imgBounds = juce::Rectangle<float> (imgSize, imgSize).withCentre ({ centreX, centreY });

        auto rotation = angle - juce::MathConstants<float>::pi; // center the rotation
        auto transform = juce::AffineTransform::rotation (rotation, centreX, centreY);

        g.saveState();
        g.addTransform (transform);
        g.drawImage (knobImage, imgBounds, juce::RectanglePlacement::centred);
        g.restoreState();
    }
    else
    {
        // Default knob drawing
        auto knobRadius = radius * 0.65f;
        g.setColour (panelColour);
        g.fillEllipse (centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

        // Pointer
        juce::Path pointer;
        auto pointerLength = knobRadius * 0.8f;
        auto pointerThickness = 2.5f;
        pointer.addRectangle (-pointerThickness * 0.5f, -pointerLength, pointerThickness, pointerLength);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
        g.setColour (knobColour);
        g.fillPath (pointer);
    }
}

void StemForgeLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float minSliderPos, float maxSliderPos,
                                              juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearHorizontal || style == juce::Slider::LinearVertical)
    {
        auto trackWidth = 4.0f;
        juce::Point<float> startPoint (style == juce::Slider::LinearHorizontal ? (float) x : (float) x + (float) width * 0.5f,
                                        style == juce::Slider::LinearHorizontal ? (float) y + (float) height * 0.5f : (float) (y + height));
        juce::Point<float> endPoint (style == juce::Slider::LinearHorizontal ? (float) (x + width) : startPoint.x,
                                      style == juce::Slider::LinearHorizontal ? startPoint.y : (float) y);

        // Track background
        g.setColour (panelColour.brighter (0.1f));
        g.drawLine ({startPoint, endPoint}, trackWidth);

        // Active track
        juce::Point<float> thumbPoint (style == juce::Slider::LinearHorizontal ? sliderPos : startPoint.x,
                                        style == juce::Slider::LinearHorizontal ? startPoint.y : sliderPos);
        g.setColour (sliderColour);
        g.drawLine ({startPoint, thumbPoint}, trackWidth);

        // Thumb
        g.setColour (sliderColour);
        g.fillEllipse (thumbPoint.x - 6.0f, thumbPoint.y - 6.0f, 12.0f, 12.0f);
    }
    else
    {
        juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
    }
}

void StemForgeLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                          int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<int> (0, 0, width, height).toFloat();
    g.setColour (panelColour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (knobColour.withAlpha (0.5f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    // Arrow
    auto arrowZone = juce::Rectangle<int> (width - 20, 0, 20, height).toFloat();
    juce::Path arrow;
    arrow.addTriangle (arrowZone.getCentreX() - 4.0f, arrowZone.getCentreY() - 2.0f,
                       arrowZone.getCentreX() + 4.0f, arrowZone.getCentreY() - 2.0f,
                       arrowZone.getCentreX(), arrowZone.getCentreY() + 3.0f);
    g.setColour (textColour);
    g.fillPath (arrow);
}

void StemForgeLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.setColour (textColour);
    auto textArea = label.getBorderSize().subtractedFrom (label.getLocalBounds());
    g.setFont (label.getFont());
    g.drawFittedText (label.getText(), textArea, label.getJustificationType(),
                      juce::jmax (1, (int) ((float) textArea.getHeight() / label.getFont().getHeight())),
                      label.getMinimumHorizontalScale());
}

//==============================================================================
// StemForgeAudioProcessorEditor
//==============================================================================
StemForgeAudioProcessorEditor::StemForgeAudioProcessorEditor (StemForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    customLookAndFeel.updateFromSkin (processorRef.getSkinLoader());
    setLookAndFeel (&customLookAndFeel);

    auto& vts = processorRef.getValueTreeState();

    // Header
    instrumentNameLabel.setText (processorRef.getSkinLoader().getInstrumentName(), juce::dontSendNotification);
    instrumentNameLabel.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    instrumentNameLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (instrumentNameLabel);

    if (processorRef.getSkinLoader().hasLogoImage())
    {
        logoComponent.setImage (processorRef.getSkinLoader().getLogoImage());
        addAndMakeVisible (logoComponent);
    }

    backgroundImage = processorRef.getSkinLoader().getBackgroundImage();

    // ADSR
    setupSlider (attackSlider, attackLabel, "A");
    setupSlider (decaySlider, decayLabel, "D");
    setupSlider (sustainSlider, sustainLabel, "S");
    setupSlider (releaseSlider, releaseLabel, "R");
    attackAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "attack", attackSlider);
    decayAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "decay", decaySlider);
    sustainAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "sustain", sustainSlider);
    releaseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "release", releaseSlider);

    // Filter
    filterTypeCombo.addItem ("LowPass", 1);
    filterTypeCombo.addItem ("HighPass", 2);
    filterTypeCombo.addItem ("BandPass", 3);
    addAndMakeVisible (filterTypeCombo);
    filterTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (vts, "filter_type", filterTypeCombo);

    setupSlider (filterCutoffSlider, filterCutoffLabel, "Cutoff");
    setupSlider (filterResoSlider, filterResoLabel, "Reso");
    setupSlider (filterEnvAmountSlider, filterEnvLabel, "EnvAmt");
    filterCutoffAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "filter_cutoff", filterCutoffSlider);
    filterResoAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "filter_resonance", filterResoSlider);
    filterEnvAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "filter_env_amount", filterEnvAmountSlider);

    // Pitch
    setupSlider (pitchCoarseSlider, pitchCoarseLabel, "Coarse");
    setupSlider (pitchFineSlider, pitchFineLabel, "Fine");
    pitchCoarseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "pitch_coarse", pitchCoarseSlider);
    pitchFineAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "pitch_fine", pitchFineSlider);

    // LFOs
    setupSlider (lfo1RateSlider, lfo1Label, "LFO1 Rate");
    setupSlider (lfo1DepthSlider, lfo1Label, "");
    lfo1ShapeCombo.addItem ("Sine", 1);
    lfo1ShapeCombo.addItem ("Tri", 2);
    lfo1ShapeCombo.addItem ("Saw", 3);
    lfo1ShapeCombo.addItem ("Square", 4);
    lfo1ShapeCombo.addItem ("S&H", 5);
    addAndMakeVisible (lfo1ShapeCombo);

    setupSlider (lfo2RateSlider, lfo2Label, "LFO2 Rate");
    setupSlider (lfo2DepthSlider, lfo2Label, "");
    lfo2ShapeCombo.addItem ("Sine", 1);
    lfo2ShapeCombo.addItem ("Tri", 2);
    lfo2ShapeCombo.addItem ("Saw", 3);
    lfo2ShapeCombo.addItem ("Square", 4);
    lfo2ShapeCombo.addItem ("S&H", 5);
    addAndMakeVisible (lfo2ShapeCombo);

    lfo1RateAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "lfo1_rate", lfo1RateSlider);
    lfo1DepthAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "lfo1_depth", lfo1DepthSlider);
    lfo1ShapeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (vts, "lfo1_shape", lfo1ShapeCombo);
    lfo2RateAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "lfo2_rate", lfo2RateSlider);
    lfo2DepthAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "lfo2_depth", lfo2DepthSlider);
    lfo2ShapeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (vts, "lfo2_shape", lfo2ShapeCombo);

    // Effects tabs
    addAndMakeVisible (effectsTabs);

    // Reverb tab
    auto* reverbTab = new juce::Component();
    setupSlider (reverbSizeSlider, *new juce::Label(), "Size");
    setupSlider (reverbDampSlider, *new juce::Label(), "Damp");
    setupSlider (reverbMixSlider, *new juce::Label(), "Mix");
    reverbTab->addAndMakeVisible (reverbSizeSlider);
    reverbTab->addAndMakeVisible (reverbDampSlider);
    reverbTab->addAndMakeVisible (reverbMixSlider);
    reverbSizeAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "reverb_size", reverbSizeSlider);
    reverbDampAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "reverb_damping", reverbDampSlider);
    reverbMixAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "reverb_mix", reverbMixSlider);
    effectsTabs.addTab ("Reverb", processorRef.getSkinLoader().getPanelColour(), reverbTab, true);

    // Delay tab
    auto* delayTab = new juce::Component();
    setupSlider (delayTimeSlider, *new juce::Label(), "Time");
    setupSlider (delayFeedbackSlider, *new juce::Label(), "Feedback");
    setupSlider (delayMixSlider, *new juce::Label(), "Mix");
    delayTab->addAndMakeVisible (delayTimeSlider);
    delayTab->addAndMakeVisible (delayFeedbackSlider);
    delayTab->addAndMakeVisible (delayMixSlider);
    delayTimeAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "delay_time", delayTimeSlider);
    delayFeedbackAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "delay_feedback", delayFeedbackSlider);
    delayMixAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "delay_mix", delayMixSlider);
    effectsTabs.addTab ("Delay", processorRef.getSkinLoader().getPanelColour(), delayTab, true);

    // Chorus tab
    auto* chorusTab = new juce::Component();
    setupSlider (chorusRateSlider, *new juce::Label(), "Rate");
    setupSlider (chorusDepthSlider, *new juce::Label(), "Depth");
    setupSlider (chorusMixSlider, *new juce::Label(), "Mix");
    chorusTab->addAndMakeVisible (chorusRateSlider);
    chorusTab->addAndMakeVisible (chorusDepthSlider);
    chorusTab->addAndMakeVisible (chorusMixSlider);
    chorusRateAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "chorus_rate", chorusRateSlider);
    chorusDepthAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "chorus_depth", chorusDepthSlider);
    chorusMixAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "chorus_mix", chorusMixSlider);
    effectsTabs.addTab ("Chorus", processorRef.getSkinLoader().getPanelColour(), chorusTab, true);

    // EQ tab
    auto* eqTab = new juce::Component();
    setupSlider (eqLowSlider, *new juce::Label(), "Low");
    setupSlider (eqMidSlider, *new juce::Label(), "Mid");
    setupSlider (eqMidFreqSlider, *new juce::Label(), "MidFreq");
    setupSlider (eqHighSlider, *new juce::Label(), "High");
    eqTab->addAndMakeVisible (eqLowSlider);
    eqTab->addAndMakeVisible (eqMidSlider);
    eqTab->addAndMakeVisible (eqMidFreqSlider);
    eqTab->addAndMakeVisible (eqHighSlider);
    eqLowAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "eq_low_gain", eqLowSlider);
    eqMidAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "eq_mid_gain", eqMidSlider);
    eqMidFreqAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "eq_mid_freq", eqMidFreqSlider);
    eqHighAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "eq_high_gain", eqHighSlider);
    effectsTabs.addTab ("EQ", processorRef.getSkinLoader().getPanelColour(), eqTab, true);

    // Distortion tab
    auto* distTab = new juce::Component();
    setupSlider (distDriveSlider, *new juce::Label(), "Drive");
    setupSlider (distMixSlider, *new juce::Label(), "Mix");
    distTypeCombo.addItem ("Soft Clip", 1);
    distTypeCombo.addItem ("Hard Clip", 2);
    distTypeCombo.addItem ("Tube", 3);
    distTypeCombo.addItem ("BitCrush", 4);
    distTab->addAndMakeVisible (distDriveSlider);
    distTab->addAndMakeVisible (distMixSlider);
    distTab->addAndMakeVisible (distTypeCombo);
    distDriveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "dist_drive", distDriveSlider);
    distMixAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "dist_mix", distMixSlider);
    distTypeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (vts, "dist_type", distTypeCombo);
    effectsTabs.addTab ("Distortion", processorRef.getSkinLoader().getPanelColour(), distTab, true);

    // Mod Matrix
    for (int i = 0; i < ModMatrix::kNumSlots; ++i)
    {
        auto& row = modSlotRows[(size_t) i];

        row.sourceCombo.addItem ("None", 1);
        row.sourceCombo.addItem ("LFO1", 2);
        row.sourceCombo.addItem ("LFO2", 3);
        row.sourceCombo.addItem ("FilterEnv", 4);
        row.sourceCombo.addItem ("PitchEnv", 5);
        row.sourceCombo.addItem ("Velocity", 6);
        row.sourceCombo.addItem ("Aftertouch", 7);
        row.sourceCombo.addItem ("ModWheel", 8);
        row.sourceCombo.addItem ("PitchBend", 9);
        row.sourceCombo.addItem ("KeyTrack", 10);
        addAndMakeVisible (row.sourceCombo);

        row.destCombo.addItem ("None", 1);
        row.destCombo.addItem ("Volume", 2);
        row.destCombo.addItem ("Pan", 3);
        row.destCombo.addItem ("Pitch", 4);
        row.destCombo.addItem ("FilterCutoff", 5);
        row.destCombo.addItem ("FilterReso", 6);
        row.destCombo.addItem ("LFO1Rate", 7);
        row.destCombo.addItem ("LFO1Depth", 8);
        row.destCombo.addItem ("ReverbMix", 9);
        row.destCombo.addItem ("DelayTime", 10);
        row.destCombo.addItem ("SampleStart", 11);
        addAndMakeVisible (row.destCombo);

        row.amountSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        row.amountSlider.setRange (-1.0, 1.0, 0.01);
        row.amountSlider.setValue (0.0);
        row.amountSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 45, 20);
        addAndMakeVisible (row.amountSlider);
    }

    // Master
    setupSlider (masterVolumeSlider, masterVolLabel, "Volume");
    masterVolumeSlider.setSliderStyle (juce::Slider::LinearVertical);
    setupSlider (masterPanSlider, masterPanLabel, "Pan");

    polyphonyCombo.addItem ("1", 1);
    polyphonyCombo.addItem ("4", 2);
    polyphonyCombo.addItem ("8", 3);
    polyphonyCombo.addItem ("16", 4);
    polyphonyCombo.addItem ("32", 5);
    addAndMakeVisible (polyphonyCombo);
    polyLabel.setText ("Poly", juce::dontSendNotification);
    polyLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (polyLabel);

    masterVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "volume", masterVolumeSlider);
    masterPanAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (vts, "pan", masterPanSlider);
    polyAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (vts, "polyphony", polyphonyCombo);

    setSize (900, 600);
    setResizable (true, true);
    setResizeLimits (720, 480, 1440, 960);
}

StemForgeAudioProcessorEditor::~StemForgeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void StemForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (backgroundImage.isValid())
        g.drawImage (backgroundImage, getLocalBounds().toFloat());
    else
        g.fillAll (processorRef.getSkinLoader().getBackgroundColour());

    // Header bar
    auto headerBounds = getLocalBounds().removeFromTop (60);
    g.setColour (processorRef.getSkinLoader().getHeaderColour().withAlpha (0.85f));
    g.fillRect (headerBounds);

    // Section labels
    g.setColour (processorRef.getSkinLoader().getTextColour().withAlpha (0.4f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("ENVELOPE", 10, 65, 280, 15, juce::Justification::centredLeft);
    g.drawText ("FILTER", 300, 65, 200, 15, juce::Justification::centredLeft);
    g.drawText ("PITCH", 510, 65, 120, 15, juce::Justification::centredLeft);
    g.drawText ("LFO", 640, 65, 200, 15, juce::Justification::centredLeft);
}

void StemForgeAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();

    // Header (60px)
    auto header = bounds.removeFromTop (60);
    instrumentNameLabel.setBounds (header.removeFromLeft (400).reduced (10, 5));
    if (processorRef.getSkinLoader().hasLogoImage())
        logoComponent.setBounds (header.removeFromRight (120).reduced (5));

    // Main controls area (150px)
    auto controlArea = bounds.removeFromTop (150);
    auto adsrArea = controlArea.removeFromLeft (280).reduced (5, 20);
    int knobSize = 60;
    attackSlider.setBounds (adsrArea.removeFromLeft (knobSize).reduced (2));
    attackLabel.setBounds (attackSlider.getX(), attackSlider.getBottom(), knobSize, 15);
    decaySlider.setBounds (adsrArea.removeFromLeft (knobSize).reduced (2));
    decayLabel.setBounds (decaySlider.getX(), decaySlider.getBottom(), knobSize, 15);
    sustainSlider.setBounds (adsrArea.removeFromLeft (knobSize).reduced (2));
    sustainLabel.setBounds (sustainSlider.getX(), sustainSlider.getBottom(), knobSize, 15);
    releaseSlider.setBounds (adsrArea.removeFromLeft (knobSize).reduced (2));
    releaseLabel.setBounds (releaseSlider.getX(), releaseSlider.getBottom(), knobSize, 15);

    auto filterArea = controlArea.removeFromLeft (200).reduced (5, 20);
    filterTypeCombo.setBounds (filterArea.removeFromTop (25).reduced (2));
    auto filterKnobs = filterArea;
    filterCutoffSlider.setBounds (filterKnobs.removeFromLeft (55).reduced (2));
    filterResoSlider.setBounds (filterKnobs.removeFromLeft (55).reduced (2));
    filterEnvAmountSlider.setBounds (filterKnobs.removeFromLeft (55).reduced (2));

    auto pitchArea = controlArea.removeFromLeft (120).reduced (5, 20);
    pitchCoarseSlider.setBounds (pitchArea.removeFromLeft (55).reduced (2));
    pitchFineSlider.setBounds (pitchArea.removeFromLeft (55).reduced (2));

    auto lfoArea = controlArea.reduced (5, 20);
    auto lfo1Area = lfoArea.removeFromLeft (lfoArea.getWidth() / 2);
    lfo1ShapeCombo.setBounds (lfo1Area.removeFromTop (25).reduced (2));
    lfo1RateSlider.setBounds (lfo1Area.removeFromLeft (55).reduced (2));
    lfo1DepthSlider.setBounds (lfo1Area.removeFromLeft (55).reduced (2));

    lfo2ShapeCombo.setBounds (lfoArea.removeFromTop (25).reduced (2));
    lfo2RateSlider.setBounds (lfoArea.removeFromLeft (55).reduced (2));
    lfo2DepthSlider.setBounds (lfoArea.removeFromLeft (55).reduced (2));

    // Effects tabs (180px)
    auto fxArea = bounds.removeFromTop (180);
    effectsTabs.setBounds (fxArea.reduced (5));

    // Layout effect tab contents
    for (int i = 0; i < effectsTabs.getNumTabs(); ++i)
    {
        auto* tab = effectsTabs.getTabContentComponent (i);
        if (tab == nullptr) continue;
        auto tabBounds = tab->getLocalBounds().reduced (10);
        int kw = 70;

        if (i == 0) // Reverb
        {
            reverbSizeSlider.setBounds (tabBounds.removeFromLeft (kw));
            reverbDampSlider.setBounds (tabBounds.removeFromLeft (kw));
            reverbMixSlider.setBounds (tabBounds.removeFromLeft (kw));
        }
        else if (i == 1) // Delay
        {
            delayTimeSlider.setBounds (tabBounds.removeFromLeft (kw));
            delayFeedbackSlider.setBounds (tabBounds.removeFromLeft (kw));
            delayMixSlider.setBounds (tabBounds.removeFromLeft (kw));
        }
        else if (i == 2) // Chorus
        {
            chorusRateSlider.setBounds (tabBounds.removeFromLeft (kw));
            chorusDepthSlider.setBounds (tabBounds.removeFromLeft (kw));
            chorusMixSlider.setBounds (tabBounds.removeFromLeft (kw));
        }
        else if (i == 3) // EQ
        {
            eqLowSlider.setBounds (tabBounds.removeFromLeft (kw));
            eqMidSlider.setBounds (tabBounds.removeFromLeft (kw));
            eqMidFreqSlider.setBounds (tabBounds.removeFromLeft (kw));
            eqHighSlider.setBounds (tabBounds.removeFromLeft (kw));
        }
        else if (i == 4) // Distortion
        {
            distTypeCombo.setBounds (tabBounds.removeFromTop (25).removeFromLeft (120));
            distDriveSlider.setBounds (tabBounds.removeFromLeft (kw));
            distMixSlider.setBounds (tabBounds.removeFromLeft (kw));
        }
    }

    // Mod Matrix (remaining - footer)
    auto footer = bounds.removeFromBottom (50);
    auto modArea = bounds.reduced (5);

    // Mod matrix rows
    int rowHeight = juce::jmin (25, modArea.getHeight() / ModMatrix::kNumSlots);
    for (int i = 0; i < ModMatrix::kNumSlots; ++i)
    {
        auto row = modArea.removeFromTop (rowHeight);
        auto& mr = modSlotRows[(size_t) i];
        mr.sourceCombo.setBounds (row.removeFromLeft (120).reduced (1));
        mr.destCombo.setBounds (row.removeFromLeft (120).reduced (1));
        mr.amountSlider.setBounds (row.reduced (1));
    }

    // Footer
    masterVolumeSlider.setBounds (footer.removeFromLeft (60).reduced (2));
    masterVolLabel.setBounds (masterVolumeSlider.getX(), footer.getY() - 15, 60, 15);
    masterPanSlider.setBounds (footer.removeFromLeft (60).reduced (2));
    masterPanLabel.setBounds (masterPanSlider.getX(), footer.getY() - 15, 60, 15);
    polyphonyCombo.setBounds (footer.removeFromLeft (80).reduced (5, 10));
    polyLabel.setBounds (polyphonyCombo.getX(), footer.getY() - 15, 80, 15);
}

void StemForgeAudioProcessorEditor::setupSlider (juce::Slider& slider, juce::Label& label,
                                                   const juce::String& text, juce::Slider::SliderStyle style)
{
    slider.setSliderStyle (style);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 15);
    addAndMakeVisible (slider);

    if (text.isNotEmpty())
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::FontOptions (10.0f));
        addAndMakeVisible (label);
    }
}

void StemForgeAudioProcessorEditor::setupComboBox (juce::ComboBox& combo, const juce::StringArray& items)
{
    for (int i = 0; i < items.size(); ++i)
        combo.addItem (items[i], i + 1);
    addAndMakeVisible (combo);
}
