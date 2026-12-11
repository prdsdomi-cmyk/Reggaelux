#pragma once
#include "PluginProcessor.h"
#include "ui/Pages.h"
#include "ui/WtEditor.h"
#include "ui/PresetBrowser.h"

// Selector de presets que muestra "CATEGORÍA · NOMBRE".
class PresetBox : public juce::ComboBox
{
public:
    PresetBox() { setColour (juce::ComboBox::textColourId, juce::Colours::transparentBlack); }
    void paintOverChildren (juce::Graphics&) override;
    juce::String category, name;
};

// Teclado con teclas negras planas y nota pulsada en lima.
class KeyboardView : public juce::MidiKeyboardComponent
{
public:
    using juce::MidiKeyboardComponent::MidiKeyboardComponent;
    void drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour fill) override
    {
        g.setColour (isDown ? ui::col::lime : (isOver ? fill.brighter (0.25f) : fill));
        g.fillRoundedRectangle (area.withTrimmedTop (-4.0f), 3.0f);
    }
};

// Todo el contenido vive en un lienzo fijo de 1400x788 que se escala con la ventana.
class ReggaeluxContent : public juce::Component, public juce::DragAndDropContainer, public ui::WtEditHost, private juce::Timer
{
public:
    static constexpr int W = 1400, H = 788;
    explicit ReggaeluxContent (ReggaeluxProcessor&);
    ~ReggaeluxContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void showPage (int index);
    void refreshPresets();
    void openWavetableEditor (int osc) override;
    void closeWavetableEditor();

private:
    void timerCallback() override;
    void savePresetDialog();

    ReggaeluxProcessor& proc;
    ui::LnF lnf;

    juce::OwnedArray<juce::TextButton> tabs;
    juce::TextButton prev { "prev" }, next { "next" }, save { "GUARDAR" };
    PresetBox presetBox;
    ui::Meter meter;

    ui::SynthPage synthPage;
    ui::FxPage fxPage;
    ui::MatrixPage matrixPage;
    ui::SettingsPage settingsPage;
    ui::PresetBrowser browser;
    juce::Component* pages[5] {};
    ui::WtEditor wtEditor;

    ui::Wheel pitchWheel, modWheel;
    KeyboardView keyboard;
    juce::String shownPreset;
    int presetCount = -1;
};

class ReggaeluxEditor : public juce::AudioProcessorEditor
{
public:
    explicit ReggaeluxEditor (ReggaeluxProcessor&);
    void resized() override;
    void showPage (int i) { content.showPage (i); }
    void openWavetableEditor (int o) { content.openWavetableEditor (o); }

private:
    ReggaeluxContent content;
    juce::TooltipWindow tooltips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReggaeluxEditor)
};
