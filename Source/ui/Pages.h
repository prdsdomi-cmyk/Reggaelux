#pragma once
#include "Widgets.h"

namespace ui
{
using KnobPtr = std::unique_ptr<RKnob>;

// Pestaña simple (estilo "tab" del LookAndFeel).
class TabButton : public juce::TextButton
{
public:
    explicit TabButton (const juce::String& t) : juce::TextButton (t) { getProperties().set ("tab", true); }
};

//==============================================================================
class OscPanel : public juce::Component
{
public:
    OscPanel (ReggaeluxProcessor&, int osc);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    ReggaeluxProcessor& proc;
    int osc;
    PowerButton power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt;
    WavetableView view;
    ChoiceBox wt, dest;
    juce::TextButton edit { "EDITAR TABLA" };
    std::vector<KnobPtr> knobs;
    std::unique_ptr<juce::FileChooser> chooser;
};

class SampleView : public juce::Component, private juce::Timer
{
public:
    explicit SampleView (ReggaeluxProcessor& p) : proc (p) { startTimerHz (4); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    ReggaeluxProcessor& proc;
    const rx::SampleData* shown = nullptr;
    mutable int type = -1;
    mutable bool on = false;
};

class SamplerPanel : public juce::Component, private juce::Timer
{
public:
    explicit SamplerPanel (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    ReggaeluxProcessor& proc;
    PowerButton power;
    juce::ToggleButton loop { "LOOP" }, key { "SIGUE TECLADO" }, oneShot { "ONE-SHOT" };
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt, loopAtt, keyAtt, oneShotAtt;
    ChoiceBox type, dest;
    juce::TextButton load;
    SampleView view;
    std::vector<KnobPtr> knobs;
    std::unique_ptr<juce::FileChooser> chooser;
};

// Fila resumen de un oscilador que no está a la vista: encendido, nombre, tabla, destino.
class SourceSummary : public juce::Component, private juce::Timer
{
public:
    SourceSummary (ReggaeluxProcessor&, int index);   // 0..2 = OSC, 3 = SAMPLER
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onSelect;
private:
    void timerCallback() override { repaint(); }
    ReggaeluxProcessor& proc;
    int index;
    PowerButton power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt;
};

class OscSection : public juce::Component
{
public:
    explicit OscSection (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int i);
private:
    juce::OwnedArray<OscPanel> oscs;
    SamplerPanel sampler;
    juce::OwnedArray<TabButton> tabs;
    juce::OwnedArray<SourceSummary> summaries;
    int current = 0;
};

//==============================================================================
class FilterPanel : public juce::Component
{
public:
    FilterPanel (ReggaeluxProcessor&, int filter);
    void resized() override;
private:
    int filter;
    PowerButton power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt;
    ChoiceBox type;
    FilterView view;
    std::vector<KnobPtr> knobs;
};

class FilterSection : public juce::Component
{
public:
    explicit FilterSection (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int f);
private:
    juce::OwnedArray<FilterPanel> filters;
    juce::OwnedArray<TabButton> tabs;
    ChoiceBox route;
};

//==============================================================================
class EnvPanel : public juce::Component
{
public:
    explicit EnvPanel (ReggaeluxProcessor&);
    void resized() override;
    void select (int e);
private:
    EnvView view;
    std::vector<KnobPtr> knobs;
};

class LfoPanel : public juce::Component
{
public:
    explicit LfoPanel (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int l);
private:
    ChoiceBox shape, sync, mode;
    LfoView view;
    std::vector<KnobPtr> knobs;
};

class ModSection : public juce::Component
{
public:
    explicit ModSection (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int i);   // 0..2 ENV, 3..5 LFO
private:
    juce::OwnedArray<SourceButton> tabs;
    EnvPanel env;
    LfoPanel lfo;
    int current = 0;
};

//==============================================================================
// Barra lateral: fuentes de modulación (arrastrables) con cuántos destinos tiene cada una + macros.
class SourceRow : public SourceButton
{
public:
    SourceRow (ReggaeluxProcessor& p, const juce::String& text, int src, juce::Colour dot)
        : SourceButton (text, src), proc (p), dot (dot) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    ReggaeluxProcessor& proc;
    juce::Colour dot;
};

class ModSidebar : public juce::Component, private juce::Timer
{
public:
    explicit ModSidebar (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { for (auto* r : rows) r->repaint(); }
    juce::OwnedArray<SourceRow> rows;
    std::vector<KnobPtr> macros;
};

//==============================================================================
class ArpStrip : public juce::Component, private juce::Timer
{
public:
    explicit ArpStrip (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    juce::Rectangle<float> stepRect (int i) const;
    ReggaeluxProcessor& proc;
    PowerButton on;
    juce::ToggleButton latch { "LATCH" };
    std::unique_ptr<APVTS::ButtonAttachment> onAtt, latchAtt;
    ChoiceBox mode, rate, rhythm;
    std::vector<KnobPtr> knobs;   // octavas, gate, swing, voces, glide
    int lastStep = -2, lastRhythm = -1;
    bool lastOn = false;
};

class SynthPage : public juce::Component
{
public:
    explicit SynthPage (ReggaeluxProcessor&);
    void resized() override;
private:
    OscSection oscs;
    FilterSection filters;
    ModSection mods;
    ModSidebar sidebar;
    ArpStrip arp;
};

//==============================================================================
class FxPanel : public juce::Component
{
public:
    struct K { const char* id; const char* label; };
    FxPanel (ReggaeluxProcessor&, const juce::String& title, const juce::String& desc, const char* onId,
             std::vector<K> knobs, const char* choiceId = nullptr);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::String title, desc;
    PowerButton power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt;
    std::vector<KnobPtr> knobs;
    std::unique_ptr<ChoiceBox> choice;
};

class FxPage : public juce::Component
{
public:
    explicit FxPage (ReggaeluxProcessor&);
    void resized() override;
private:
    juce::OwnedArray<FxPanel> panels;
};

class MatrixRow : public juce::Component
{
public:
    MatrixRow (ReggaeluxProcessor&, int slot);
    void paint (juce::Graphics&) override;
    void lookAndFeelChanged() override { value.setFont (monoFont (11.5f)); }
    void resized() override;
private:
    ReggaeluxProcessor& proc;
    int slot;
    ChoiceBox src, dst;
    juce::Slider amt;
    std::unique_ptr<APVTS::SliderAttachment> amtAtt;
    juce::Label value;
    juce::TextButton clear { "X" };
};

class MatrixPage : public juce::Component, private juce::Timer
{
public:
    explicit MatrixPage (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    juce::OwnedArray<MatrixRow> rows;
};

class SettingsPage : public juce::Component
{
public:
    explicit SettingsPage (ReggaeluxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    ReggaeluxProcessor& proc;
    std::vector<KnobPtr> knobs;
    juce::ToggleButton legato { "LEGATO (MONO SIN RE-DISPARO)" };
    std::unique_ptr<APVTS::ButtonAttachment> legatoAtt;
    ChoiceBox route;
    juce::TextButton openFolder { "ABRIR CARPETA DE PRESETS" };
};
} // namespace ui
