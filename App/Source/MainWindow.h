#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "AudioLoader.h"
#include "WaveformDisplay.h"
#include "TransportControls.h"
#include "StemSeparator.h"
#include "StemPanel.h"
#include "NoteSlicerBridge.h"
#include "SamplePreview.h"
#include "SkinEditor.h"
#include "ExportPanel.h"

class MainContentComponent : public juce::Component,
                             public juce::MenuBarModel
{
public:
    MainContentComponent();
    ~MainContentComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    // MenuBarModel
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex (int menuIndex, const juce::String& menuName) override;
    void menuItemSelected (int menuItemID, int topLevelMenuIndex) override;

private:
    enum class AppState { Empty, FileLoaded, Separating, StemsSeparated, BuildingVST3 };
    AppState appState = AppState::Empty;

    void openFile();
    void startSeparation();
    void onStemsSeparated (const StemSeparator::StemPaths& paths);
    void showBuildVST3Panel (const juce::File& stemFile, const juce::String& stemName);
    void updateStatusBar (const juce::String& message);
    bool tryOpenAudioDevice();
    void showAudioSettings();

    AudioLoader audioLoader;
    std::unique_ptr<juce::MenuBarComponent> menuBar;

    std::unique_ptr<WaveformDisplay> waveformDisplay;
    std::unique_ptr<TransportControls> transportControls;
    juce::TextButton separateButton { "Separate Instruments" };

    std::unique_ptr<StemSeparator> stemSeparator;
    std::unique_ptr<StemPanel> stemPanel;

    // VST3 build panel (shown per stem on demand)
    std::unique_ptr<SamplePreview> samplePreview;
    std::unique_ptr<SkinEditor> skinEditor;
    std::unique_ptr<ExportPanel> exportPanel;

    juce::Label statusBar;

    juce::AudioDeviceManager deviceManager;
    juce::AudioSourcePlayer audioSourcePlayer;
    juce::AudioTransportSource transportSource;
    bool audioDeviceReady = false;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

    juce::File currentFile;
    juce::AudioBuffer<float> currentBuffer;
    double currentSampleRate = 0.0;

    // Selection playback bounds (in seconds)
    double selectionStartSec = 0.0;
    double selectionEndSec   = 0.0;
    bool playingSelection    = false;

    // Currently selected stem for VST3 build
    juce::File currentStemFile;
    juce::String currentStemName;

    // Timer to stop at selection end
    class SelectionPlaybackMonitor : public juce::Timer
    {
    public:
        MainContentComponent& owner;
        SelectionPlaybackMonitor (MainContentComponent& o) : owner (o) {}
        void timerCallback() override;
    };
    std::unique_ptr<SelectionPlaybackMonitor> playbackMonitor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainContentComponent)
};

class MainWindow : public juce::DocumentWindow
{
public:
    explicit MainWindow (const juce::String& name);
    void closeButtonPressed() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
};
