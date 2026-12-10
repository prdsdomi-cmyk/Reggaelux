#pragma once
#include "Look.h"
#include "../PluginProcessor.h"

namespace ui
{
using APVTS = juce::AudioProcessorValueTreeState;

// Perilla: muestra anillos de modulación, acepta fuentes arrastradas y (opcional) es fuente ella misma.
class RKnob : public juce::Component, public juce::DragAndDropTarget, private juce::Timer
{
public:
    RKnob (ReggaeluxProcessor&, const juce::String& paramId, const juce::String& text, juce::Colour, int source = 0, bool big = false);
    void setParam (const juce::String& paramId, const juce::String& text);
    void setCompact (bool c) { compact = c; resized(); }   // perilla a la izquierda, texto a la derecha

    void resized() override;
    void lookAndFeelChanged() override;   // vuelve a calcular las fuentes al cambiar el tamaño de la ventana
    void paintOverChildren (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { dragOver = true; repaint(); }
    void itemDragExit (const SourceDetails&) override  { dragOver = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    juce::Slider slider;
    juce::Label label, value;

private:
    std::function<void()> applyFonts;
    void updateValue();
    void timerCallback() override;
    void showModMenu();

    ReggaeluxProcessor& proc;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String paramId;
    int dest = -1, source = 0;
    bool big = false, dragOver = false, dragging = false, compact = false;
    juce::Colour colour;
    float lastDisp = -2.0f, lastHash = 0.0f;
};

// Botón que también se puede arrastrar como fuente de modulación.
class SourceButton : public juce::TextButton
{
public:
    SourceButton (const juce::String& text, int src) : juce::TextButton (text), source (src) {}
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int source;
private:
    bool dragging = false;
};

class PowerButton : public juce::ToggleButton
{
public:
    PowerButton() { getProperties().set ("power", true); }
};

// Lo implementa el contenedor principal para abrir el editor de wavetables.
struct WtEditHost
{
    virtual ~WtEditHost() = default;
    virtual void openWavetableEditor (int osc) = 0;
};

juce::String formatValue (const juce::String& paramId, float value);
void drawWavetable3D (juce::Graphics&, juce::Rectangle<float>, const rx::Wavetable&, float pos, float alpha, int maxRows);

class WavetableView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    WavetableView (ReggaeluxProcessor& p, int osc);
    void paint (juce::Graphics&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    ReggaeluxProcessor& proc;
    int osc;
    const rx::Wavetable* cached = nullptr;   // solo para detectar cambios, nunca se desreferencia
    int lastVer = -1;
    float lastPos = -1.0f;
    bool lastOn = true;
};

class FilterView : public juce::Component, private juce::Timer
{
public:
    FilterView (ReggaeluxProcessor& p, int filter);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    void recompute (int type, float cut, float res, float drv, float mix);
    ReggaeluxProcessor& proc;
    int filter;
    std::vector<float> response;   // dB por punto
    float key[7] {};
    bool on = true;
};

class EnvView : public juce::Component, private juce::Timer
{
public:
    explicit EnvView (ReggaeluxProcessor& p) : proc (p) { startTimerHz (20); }
    void setEnv (int e) { env = e; for (auto& k : key) k = -1.0f; repaint(); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    ReggaeluxProcessor& proc;
    int env = 0;
    float key[4] {};
};

class LfoView : public juce::Component, private juce::Timer
{
public:
    explicit LfoView (ReggaeluxProcessor& p) : proc (p) { startTimerHz (20); }
    void setLfo (int l) { lfo = l; repaint(); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    ReggaeluxProcessor& proc;
    int lfo = 0;
    int key[3] {};
};

class Meter : public juce::Component, private juce::Timer
{
public:
    explicit Meter (ReggaeluxProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    ReggaeluxProcessor& proc;
};

class MiniScope : public juce::Component, private juce::Timer
{
public:
    explicit MiniScope (ReggaeluxProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    ReggaeluxProcessor& proc;
};

class Wheel : public juce::Component
{
public:
    Wheel (ReggaeluxProcessor& p, bool isPitch);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    ReggaeluxProcessor& proc;
    bool pitch;
    juce::Slider slider;
};

// Selector ligado a un parámetro de elección, con elementos extra opcionales (p. ej. "IMPORTAR...").
class ChoiceBox : public juce::ComboBox
{
public:
    ChoiceBox (ReggaeluxProcessor& p, const juce::String& paramId);
    void setParam (const juce::String& paramId);
    std::function<void (int extraId)> onExtra;   // ids >= 1000
    void addExtra (const juce::String& text, int id) { addSeparator(); addItem (text, id); }
private:
    ReggaeluxProcessor& proc;
    std::unique_ptr<juce::ParameterAttachment> att;
    bool updating = false;
};
} // namespace ui
