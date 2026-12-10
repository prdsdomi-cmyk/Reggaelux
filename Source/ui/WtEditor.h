#pragma once
#include "Widgets.h"

namespace ui
{
class WtEditor;

// Lienzo grande: dibujar la onda o editar armónicos del keyframe seleccionado.
class WtCanvas : public juce::Component
{
public:
    explicit WtCanvas (WtEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool harmonics = false;
    static constexpr int numBars = 64;
private:
    void drawAt (juce::Point<float> p, bool line);
    void harmonicAt (juce::Point<float> p, bool zero);
    WtEditor& ed;
    juce::Point<float> last, start;
    std::vector<float> snapshot;
    float refMax = 1.0f;
    bool active = false;
};

// Línea de tiempo de 64 posiciones con los keyframes.
class WtTimeline : public juce::Component
{
public:
    explicit WtTimeline (WtEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    int posAt (float x) const;
    WtEditor& ed;
    int dragKey = -1;
    bool moved = false;
};

// Vista 3D de la tabla que está sonando.
class WtPreview : public juce::Component
{
public:
    explicit WtPreview (WtEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
private:
    WtEditor& ed;
};

class WtEditor : public juce::Component, private juce::Timer
{
public:
    explicit WtEditor (ReggaeluxProcessor&);
    void open (int osc);
    std::function<void()> onClose;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // ---- usado por los subcomponentes ----
    ReggaeluxProcessor& proc;
    rx::WtModel model;
    int osc = 0, sel = 0;
    int selectedKey() const { return model.keyAt (sel); }
    std::vector<float> displayedWave() const { return model.waveAt (sel); }
    rx::WtKey& ensureKey();           // crea un keyframe en la posición seleccionada si no hay
    void pushUndo();
    void commit();
    void select (int pos);
    void moveKey (int key, int newPos);
    void addKey (int pos);
    void removeKey (int pos);
    void refreshAll();

private:
    void timerCallback() override;
    void loadFromProcessor();
    void undo();
    void redo();
    void applyShape (int which);
    void applyOp (int which);
    void spread();

    WtCanvas canvas { *this };
    WtTimeline timeline { *this };
    WtPreview preview { *this };
    juce::TextButton drawTab { "DIBUJAR" }, harmTab { rx::U ("ARMÓNICOS") };
    juce::TextButton undoBtn { "DESHACER" }, redoBtn { "REHACER" }, importBtn { "IMPORTAR WAV" },
                     exportBtn { "EXPORTAR WAV" }, closeBtn { "LISTO" };
    juce::TextButton addBtn { "+ KEYFRAME" }, delBtn { "BORRAR KEYFRAME" }, spreadBtn { "ESPACIAR" };
    juce::ComboBox interpBox;
    juce::TextEditor nameBox;
    juce::OwnedArray<juce::TextButton> shapeBtns, opBtns;
    std::unique_ptr<juce::FileChooser> chooser;

    std::vector<rx::WtModel> undoStack, redoStack;
    int lastGen = -1, lastWtIdx = -1, lastVer = -1;
};
} // namespace ui
