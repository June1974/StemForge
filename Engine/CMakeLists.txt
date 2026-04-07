juce_add_plugin(StemForgeSampler
    PRODUCT_NAME "StemForge Sampler"
    COMPANY_NAME "StemForge"
    PLUGIN_MANUFACTURER_CODE "StFg"
    PLUGIN_CODE "StSm"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VERSION "1.0.0"
    VST3_CATEGORIES "Instrument" "Sampler"
)

target_sources(StemForgeSampler PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SkinLoader.cpp
    Source/SampleEngine.cpp
    Source/Voice.cpp
    Source/ADSREnvelope.cpp
    Source/MultiEnvelope.cpp
    Source/PitchShifter.cpp
    Source/FilterEngine.cpp
    Source/LFO.cpp
    Source/ModMatrix.cpp
    Source/FXChain.cpp
    Source/fx/Reverb.cpp
    Source/fx/Delay.cpp
    Source/fx/Chorus.cpp
    Source/fx/EQ.cpp
    Source/fx/Distortion.cpp
)

target_compile_definitions(StemForgeSampler PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(StemForgeSampler PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
