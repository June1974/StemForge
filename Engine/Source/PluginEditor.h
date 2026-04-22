#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "SkinLoader.h"
#include "ModMatrix.h"

class StemForgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StemForgeLookAndFeel();
    void updateFromSkin (const SkinLoader& skin);

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void drawLabel (juce::Graphics&, juce::Label&) override;

private:
    juce::Colour knobColour   { 0xff89b4fa };
    juce::Colour sliderColour { 0xffa6e3a1 };
    juce::Colour textColour   { 0xffcdd6f4 };
    juce::Colour panelColour  { 0xff313244 };
    juce::Colour accentColour { 0xfff38ba8 };
    juce::Image knobImage;
};

class StemForgeAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit StemForgeAudioProcessorEditor (StemForgeAudioProcessor&);
    ~StemForgeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    StemForgeAudioProcessor& processorRef;
    StemForgeLookAndFeel customLookAndFeel;

    // Header
    juce::Label instrumentNameLabel;
    juce::ImageComponent logoComponent;

    // ADSR
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAtt, decayAtt, sustainAtt, releaseAtt;

    // Filter
    juce::ComboBox filterTypeCombo;
    juce::Slider filterCutoffSlider, filterResoSlider, filterEnvAmountSlider;
    juce::Label filterTypeLabel, filterCutoffLabel, filterResoLabel, filterEnvLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterTypeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterCutoffAtt, filterResoAtt, filterEnvAtt;

    // Pitch
    juce::Slider pitchCoarseSlider, pitchFineSlider;
    juce::Label pitchCoarseLabel, pitchFineLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchCoarseAtt, pitchFineAtt;

    // LFOs
    juce::Slider lfo1RateSlider, lfo1DepthSlider, lfo2RateSlider, lfo2DepthSlider;
    juce::ComboBox lfo1ShapeCombo, lfo2ShapeCombo;
    juce::Label lfo1Label, lfo2Label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfo1RateAtt, lfo1DepthAtt, lfo2RateAtt, lfo2DepthAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfo1ShapeAtt, lfo2ShapeAtt;

    // Effects tabs
    juce::TabbedComponent effectsTabs { juce::TabbedButtonBar::TabsAtTop };

    // Reverb
    juce::Slider reverbSizeSlider, reverbDampSlider, reverbMixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbSizeAtt, reverbDampAtt, reverbMixAtt;

    // Delay
    juce::Slider delayTimeSlider, delayFeedbackSlider, delayMixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delayTimeAtt, delayFeedbackAtt, delayMixAtt;

    // Chorus
    juce::Slider chorusRateSlider, chorusDepthSlider, chorusMixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusRateAtt, chorusDepthAtt, chorusMixAtt;

    // EQ
    juce::Slider eqLowSlider, eqMidSlider, eqMidFreqSlider, eqHighSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> eqLowAtt, eqMidAtt, eqMidFreqAtt, eqHighAtt;

    // Distortion
    juce::Slider distDriveSlider, distMixSlider;
    juce::ComboBox distTypeCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> distDriveAtt, distMixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distTypeAtt;

    // Mod Matrix
    struct ModSlotRow
    {
        juce::ComboBox sourceCombo, destCombo;
        juce::Slider amountSlider;
    };
    std::array<ModSlotRow, ModMatrix::kNumSlots> modSlotRows;

    // Master
    juce::Slider masterVolumeSlider, masterPanSlider;
    juce::ComboBox polyphonyCombo;
    juce::Label masterVolLabel, masterPanLabel, polyLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolAtt, masterPanAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> polyAtt;

    // Background
    juce::Image backgroundImage;

    void setupSlider (juce::Slider& slider, juce::Label& label, const juce::String& text,
                      juce::Slider::SliderStyle style = juce::Slider::RotaryHorizontalVerticalDrag);
    void setupComboBox (juce::ComboBox& combo, const juce::StringArray& items);
    juce::Component* createEffectTab (const juce::String& name);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StemForgeAudioProcessorEditor)
};
