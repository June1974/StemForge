#pragma once
#include <JuceHeader.h>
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
    void openFile();
    void onFileLoaded (const juce::File& file, juce::AudioBuffer<float>& buffer, double sampleRate);
    void onStemsSeparated (const StemSeparator::StemPaths& paths);
    void onNotesSliced (const juce::File& stemFile, const NoteSlicerBridge::SliceResult& result);
    void updateStatusBar (const juce::String& message);

    AudioLoader audioLoader;
    std::unique_ptr<juce::MenuBarComponent> menuBar;

    std::unique_ptr<WaveformDisplay> waveformDisplay;
    std::unique_ptr<TransportControls> transportControls;
    std::unique_ptr<StemSeparator> stemSeparator;
    std::unique_ptr<StemPanel> stemPanel;
    std::unique_ptr<SamplePreview> samplePreview;
    std::unique_ptr<SkinEditor> skinEditor;
    std::unique_ptr<ExportPanel> exportPanel;

    juce::Label statusBar;

    juce::AudioDeviceManager deviceManager;
    juce::AudioSourcePlayer audioSourcePlayer;
    juce::AudioTransportSource transportSource;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

    juce::File currentFile;
    juce::AudioBuffer<float> currentBuffer;
    double currentSampleRate = 0.0;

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
