#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "VST3Builder.h"
#include "SkinEditor.h"

class ExportPanel : public juce::Component
{
public:
    ExportPanel();
    ~ExportPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void setSamplesDirectory (const juce::File& dir) { samplesDir = dir; }
    void setMappingFile (const juce::File& file) { mappingFile = file; }
    void setSkinEditor (SkinEditor* editor) { skinEditorRef = editor; }

    std::function<void (bool, const juce::String&)> onBuildComplete;

private:
    juce::Label instrumentNameLabel { {}, "Instrument Name:" };
    juce::TextEditor instrumentNameEditor;

    juce::Label vendorNameLabel { {}, "Vendor:" };
    juce::TextEditor vendorNameEditor;

    juce::Label categoryLabel { {}, "Category:" };
    juce::ComboBox categoryCombo;

    juce::Label outputDirLabel { {}, "Output Folder:" };
    juce::TextButton outputDirButton { "Browse..." };
    juce::Label outputDirPathLabel;

    juce::ToggleButton installToSystemToggle { "Install to system VST3 folder" };

    juce::TextButton buildButton { "Build VST3" };
    juce::ProgressBar progressBar { progress };
    double progress = -1.0;

    juce::File outputDir;
    juce::File samplesDir;
    juce::File mappingFile;
    SkinEditor* skinEditorRef = nullptr;

    std::unique_ptr<juce::FileChooser> fileChooser;

    void chooseOutputDir();
    void startBuild();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ExportPanel)
};
