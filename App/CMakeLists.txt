juce_add_gui_app(StemForgeApp
    PRODUCT_NAME "StemForge"
    COMPANY_NAME "StemForge"
    VERSION "1.0.0"
)

target_sources(StemForgeApp PRIVATE
    Source/Main.cpp
    Source/MainWindow.cpp
    Source/AudioLoader.cpp
    Source/WaveformDisplay.cpp
    Source/TransportControls.cpp
    Source/StemSeparator.cpp
    Source/StemPanel.cpp
    Source/NoteSlicerBridge.cpp
    Source/SamplePreview.cpp
    Source/VST3Builder.cpp
    Source/SkinEditor.cpp
    Source/ExportPanel.cpp
)

target_compile_definitions(StemForgeApp PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ASIO=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:StemForgeApp,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:StemForgeApp,JUCE_VERSION>"
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(StemForgeApp PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
