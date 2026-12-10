#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ui
{
// Paleta de marca: LIME #CFFF00 · LIGHT #F2F0EB · GRAY #2B2B2B · DARK GRAY #111111 · BLACK #0A0A0A
namespace col
{
const juce::Colour black  { 0xff0a0a0a };   // fondo
const juce::Colour dark   { 0xff111111 };   // paneles
const juce::Colour raised { 0xff181818 };   // controles sobre panel
const juce::Colour gray   { 0xff2b2b2b };   // líneas, pistas
const juce::Colour light  { 0xfff2f0eb };   // texto, controles de sonido
const juce::Colour lime   { 0xffcfff00 };   // acento: modulación, selección, encendido
const juce::Colour dim    { 0xff85837d };   // texto secundario

// nombres antiguos (los usa el resto del código)
const juce::Colour bg     = black;
const juce::Colour panelA = dark;
const juce::Colour panelB = dark;
const juce::Colour blue   = light;          // controles de sonido / neutros
const juce::Colour cyan   = lime;           // resaltes (onda actual, curva de filtro)
const juce::Colour ice    = lime;
const juce::Colour pink   = lime;           // modulación
const juce::Colour text   = light;
}

juce::Font font (float size, bool bold = true, bool italic = false);
juce::Font monoFont (float size);
void setTextBoost (float boost);   // 1 = tamaño normal
void glowText (juce::Graphics&, const juce::String&, juce::Rectangle<int>, juce::Colour, juce::Justification, float spread = 1.5f);
void drawPanel (juce::Graphics&, juce::Rectangle<int>, juce::Colour rim = col::gray);
void sectionTitle (juce::Graphics&, const juce::String&, juce::Rectangle<int>);   // "OSCILADORES" espaciado
void drawSpaced (juce::Graphics&, const juce::String&, juce::Rectangle<float>, float tracking, juce::Justification);
void drawScreen (juce::Graphics&, juce::Rectangle<float>);   // fondo de gráficas

struct KnobGeom { juce::Point<float> centre; float radius, thick, arcR; };
KnobGeom knobGeom (juce::Rectangle<float> sliderBounds, bool big);

class LnF : public juce::LookAndFeel_V4
{
public:
    LnF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
};
} // namespace ui
