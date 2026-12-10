#include "WtEditor.h"

namespace ui
{
using rx::U;
using rx::Wavetable;
using rx::WtModel;

namespace
{
constexpr int N = Wavetable::size;
constexpr int F = WtModel::numFrames;

float waveY (juce::Rectangle<float> r, float v) { return r.getCentreY() - v * r.getHeight() * 0.45f; }

void strokeWave (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<float>& w, int points = 512)
{
    juce::Path p;
    for (int i = 0; i < points; ++i)
    {
        const float x01 = (float) i / (float) (points - 1);
        const float v = w[(size_t) juce::jmin (N - 1, (int) (x01 * (N - 1)))];
        const juce::Point<float> pt (r.getX() + x01 * r.getWidth(), waveY (r, juce::jlimit (-1.1f, 1.1f, v)));
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    g.strokePath (p, juce::PathStrokeType (1.0f));
}

std::vector<float> harmonicMags (const std::vector<float>& w, int count)
{
    const auto s = rx::spectrumFromWave (w.data());
    std::vector<float> m ((size_t) count);
    for (int k = 1; k <= count; ++k) m[(size_t) k - 1] = std::abs (s[(size_t) k]);
    return m;
}
} // namespace

//==============================================================================
// Lienzo
void WtCanvas::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScreen (g, r);
    auto area = r.reduced (10.0f, 12.0f);
    const auto wave = ed.displayedWave();
    const bool isKey = ed.selectedKey() >= 0;

    if (! harmonics)
    {
        g.setColour (col::blue.withAlpha (0.12f));
        for (int i = 1; i < 16; ++i) g.drawVerticalLine (juce::roundToInt (area.getX() + area.getWidth() * i / 16.0f), area.getY(), area.getBottom());
        for (float v : { -1.0f, -0.5f, 0.5f, 1.0f }) g.drawHorizontalLine (juce::roundToInt (waveY (area, v)), area.getX(), area.getRight());
        g.setColour (col::blue.withAlpha (0.35f));
        g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());

        // keyframes vecinos como referencia
        const int k = ed.selectedKey();
        auto& keys = ed.model.keys;
        g.setColour (col::dim.withAlpha (0.25f));
        for (int i = 0; i < (int) keys.size(); ++i)
            if (i != k && std::abs (keys[(size_t) i].pos - ed.sel) <= 16)
                strokeWave (g, area, keys[(size_t) i].wave, 256);

        juce::Path p;
        for (int i = 0; i < 1024; ++i)
        {
            const float x01 = (float) i / 1023.0f;
            const float v = wave[(size_t) juce::jmin (N - 1, (int) (x01 * (N - 1)))];
            const juce::Point<float> pt (area.getX() + x01 * area.getWidth(), waveY (area, juce::jlimit (-1.1f, 1.1f, v)));
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        if (isKey)
        {
            juce::Path fill (p);
            fill.lineTo (area.getRight(), area.getCentreY());
            fill.lineTo (area.getX(), area.getCentreY());
            fill.closeSubPath();
            g.setColour (col::blue.withAlpha (0.12f));
            g.fillPath (fill);
            g.setColour (col::cyan.withAlpha (0.25f));
            g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved));
            g.setColour (col::ice);
            g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
        }
        else
        {
            juce::Path dashed;
            const float dashes[] = { 6.0f, 5.0f };
            juce::PathStrokeType (1.5f).createDashedStroke (dashed, p, dashes, 2);
            g.setColour (col::dim);
            g.fillPath (dashed);
        }
    }
    else
    {
        const auto mags = harmonicMags (wave, numBars);
        float mx = 1.0e-6f;
        for (float m : mags) mx = juce::jmax (mx, m);
        if (active) mx = refMax;
        const float bw = area.getWidth() / numBars;
        for (int i = 0; i < numBars; ++i)
        {
            const float h = juce::jlimit (0.0f, 1.0f, mags[(size_t) i] / mx);
            auto bar = juce::Rectangle<float> (area.getX() + i * bw + 1.5f, area.getBottom() - h * area.getHeight(), bw - 3.0f, h * area.getHeight());
            g.setColour (col::blue.withAlpha (0.12f));
            g.fillRect (bar.withY (area.getY()).withBottom (area.getBottom()));
            juce::ColourGradient gr (col::ice, 0, bar.getY(), col::blue, 0, area.getBottom(), false);
            g.setGradientFill (gr);
            g.fillRect (bar);
            if (i % 8 == 0 || i == numBars - 1)
            {
                g.setColour (col::dim);
                g.setFont (font (10.0f, false));
                g.drawText (juce::String (i + 1), juce::Rectangle<float> (area.getX() + i * bw - 6, area.getBottom() - 14, bw + 12, 12).toNearestInt(),
                            juce::Justification::centred, false);
            }
        }
    }

    g.setFont (font (12.0f, true));
    g.setColour (isKey ? col::cyan : col::dim);
    const juce::String status = isKey ? U ("KEYFRAME · POSICIÓN ") + juce::String (ed.sel + 1)
                                      : U ("POSICIÓN ") + juce::String (ed.sel + 1) + U (" (INTERPOLADA) · DIBUJA PARA CREAR UN KEYFRAME");
    g.drawText (status, getLocalBounds().reduced (14, 8), juce::Justification::topLeft, false);
    g.setColour (col::dim);
    g.drawText (harmonics ? U ("ARRASTRA LAS BARRAS · CLIC DERECHO = APAGAR") : U ("SHIFT = LÍNEA RECTA"),
                getLocalBounds().reduced (14, 8), juce::Justification::topRight, false);
}

void WtCanvas::mouseDown (const juce::MouseEvent& e)
{
    ed.pushUndo();
    auto& key = ed.ensureKey();
    active = true;
    start = last = e.position;
    snapshot = key.wave;
    if (harmonics)
    {
        const auto mags = harmonicMags (key.wave, numBars);
        refMax = 1.0e-6f;
        for (float m : mags) refMax = juce::jmax (refMax, m);
        if (refMax < 0.01f) refMax = 0.6f;
        harmonicAt (e.position, e.mods.isPopupMenu());
    }
    else
    {
        drawAt (e.position, false);
    }
}

void WtCanvas::mouseDrag (const juce::MouseEvent& e)
{
    if (! active) return;
    if (harmonics) harmonicAt (e.position, e.mods.isPopupMenu());
    else drawAt (e.position, e.mods.isShiftDown());
    last = e.position;
}

void WtCanvas::mouseUp (const juce::MouseEvent&)
{
    if (! active) return;
    active = false;
    ed.commit();
    ed.refreshAll();
}

void WtCanvas::drawAt (juce::Point<float> p, bool line)
{
    auto area = getLocalBounds().toFloat().reduced (10.0f, 12.0f);
    auto& w = ed.ensureKey().wave;
    auto toSample = [&area] (float x) { return juce::jlimit (0, N - 1, (int) ((x - area.getX()) / area.getWidth() * (N - 1))); };
    auto toValue = [&area] (float y) { return juce::jlimit (-1.0f, 1.0f, (area.getCentreY() - y) / (area.getHeight() * 0.45f)); };

    juce::Point<float> a = line ? start : last, b = p;
    if (line) w = snapshot;
    int s0 = toSample (a.x), s1 = toSample (b.x);
    float v0 = toValue (a.y), v1 = toValue (b.y);
    if (s0 > s1) { std::swap (s0, s1); std::swap (v0, v1); }
    for (int s = s0; s <= s1; ++s)
    {
        const float t = s1 > s0 ? (float) (s - s0) / (float) (s1 - s0) : 1.0f;
        w[(size_t) s] = v0 + (v1 - v0) * t;
    }
    ed.commit();
    repaint();
}

void WtCanvas::harmonicAt (juce::Point<float> p, bool zero)
{
    auto area = getLocalBounds().toFloat().reduced (10.0f, 12.0f);
    auto& w = ed.ensureKey().wave;
    auto s = rx::spectrumFromWave (w.data());
    const float bw = area.getWidth() / numBars;

    // todas las barras entre el último punto y este (arrastre rápido)
    const int b0 = juce::jlimit (0, numBars - 1, (int) ((last.x - area.getX()) / bw));
    const int b1 = juce::jlimit (0, numBars - 1, (int) ((p.x - area.getX()) / bw));
    const float h0 = juce::jlimit (0.0f, 1.0f, (area.getBottom() - last.y) / area.getHeight());
    const float h1 = juce::jlimit (0.0f, 1.0f, (area.getBottom() - p.y) / area.getHeight());
    const int lo = juce::jmin (b0, b1), hi = juce::jmax (b0, b1);
    for (int b = lo; b <= hi; ++b)
    {
        const float t = hi > lo ? (float) (b - b0) / (float) (b1 - b0) : 1.0f;
        const float h = zero ? 0.0f : (lo == hi ? h1 : h0 + (h1 - h0) * t);
        auto& c = s[(size_t) b + 1];
        const float phase = std::abs (c) > 1.0e-6f ? std::arg (c) : -juce::MathConstants<float>::halfPi;
        c = std::polar (h * refMax, phase);
    }
    rx::waveFromSpectrum (s, w.data());
    ed.commit();
    repaint();
}

//==============================================================================
// Línea de tiempo
int WtTimeline::posAt (float x) const
{
    return juce::jlimit (0, F - 1, (int) ((x - 8.0f) / ((float) getWidth() - 16.0f) * F));
}

void WtTimeline::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScreen (g, r);
    const float cw = (r.getWidth() - 16.0f) / F;
    auto cell = [&] (int pos) { return juce::Rectangle<float> (8.0f + pos * cw, 22.0f, cw, r.getHeight() - 30.0f); };

    // bandas de interpolación entre keyframes
    auto& keys = ed.model.keys;
    for (size_t i = 0; i + 1 < keys.size(); ++i)
    {
        auto a = cell (keys[i].pos), b = cell (keys[i + 1].pos);
        g.setColour (col::blue.withAlpha (0.10f));
        g.fillRect (juce::Rectangle<float> (a.getCentreX(), a.getY(), b.getCentreX() - a.getCentreX(), a.getHeight()));
    }
    for (int pos = 0; pos < F; ++pos)
    {
        g.setColour (col::blue.withAlpha (pos % 8 == 0 ? 0.35f : 0.12f));
        g.drawVerticalLine (juce::roundToInt (cell (pos).getX()), 22.0f, r.getBottom() - 8.0f);
        if (pos % 8 == 0)
        {
            g.setColour (col::dim);
            g.setFont (font (10.0f, false));
            g.drawText (juce::String (pos + 1), cell (pos).withY (4).withHeight (14).expanded (8, 0).toNearestInt(), juce::Justification::centred, false);
        }
    }
    for (auto& k : keys)
    {
        auto c = cell (k.pos).reduced (1.0f, 4.0f);
        g.setColour (col::blue.withAlpha (0.35f));
        g.fillRoundedRectangle (c, 2.0f);
        g.setColour (col::ice);
        juce::Path p;
        for (int i = 0; i < 24; ++i)
        {
            const float x01 = (float) i / 23.0f;
            const float v = k.wave[(size_t) juce::jmin (N - 1, (int) (x01 * (N - 1)))];
            const juce::Point<float> pt (c.getX() + x01 * c.getWidth(), c.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * c.getHeight() * 0.4f);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.strokePath (p, juce::PathStrokeType (1.0f));
        juce::Path d;
        d.addPolygon ({ c.getCentreX(), 16.0f }, 4, 5.0f, juce::MathConstants<float>::pi / 4.0f);
        g.setColour (col::cyan);
        g.fillPath (d);
    }
    auto s = cell (ed.sel).expanded (1.0f, 2.0f);
    g.setColour (col::cyan.withAlpha (0.3f));
    g.drawRoundedRectangle (s.expanded (2.0f), 3.0f, 3.0f);
    g.setColour (col::cyan);
    g.drawRoundedRectangle (s, 3.0f, 1.5f);
}

void WtTimeline::mouseDown (const juce::MouseEvent& e)
{
    const int pos = posAt (e.position.x);
    dragKey = ed.model.keyAt (pos);
    moved = false;
    if (e.mods.isPopupMenu())
    {
        ed.select (pos);
        juce::PopupMenu m;
        if (dragKey >= 0)
        {
            m.addItem (1, "Duplicar en la siguiente posición libre");
            m.addItem (2, "Borrar keyframe", ed.model.keys.size() > 1);
        }
        else
        {
            m.addItem (3, "Crear keyframe aquí");
        }
        juce::Component::SafePointer<WtTimeline> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                         [safe, pos] (int r)
                         {
                             if (safe == nullptr) return;
                             auto& ed = safe->ed;
                             if (r == 1)
                             {
                                 for (int p = pos + 1; p < F; ++p)
                                     if (ed.model.keyAt (p) < 0)
                                     {
                                         ed.pushUndo();
                                         rx::WtKey k = ed.model.keys[(size_t) ed.model.keyAt (pos)];
                                         k.pos = p;
                                         ed.model.keys.push_back (std::move (k));
                                         ed.model.sort();
                                         ed.select (p);
                                         ed.commit();
                                         break;
                                     }
                             }
                             else if (r == 2) ed.removeKey (pos);
                             else if (r == 3) ed.addKey (pos);
                             ed.refreshAll();
                         });
        dragKey = -1;
        return;
    }
    ed.select (pos);
}

void WtTimeline::mouseDrag (const juce::MouseEvent& e)
{
    if (dragKey < 0) return;
    const int pos = posAt (e.position.x);
    const int cur = ed.model.keys[(size_t) dragKey].pos;
    if (pos != cur && ed.model.keyAt (pos) < 0)
    {
        if (! moved) ed.pushUndo();
        moved = true;
        ed.moveKey (dragKey, pos);
        dragKey = ed.model.keyAt (pos);
    }
}

void WtTimeline::mouseUp (const juce::MouseEvent&)
{
    if (moved) ed.commit();
    dragKey = -1;
    moved = false;
}

void WtTimeline::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int pos = posAt (e.position.x);
    if (ed.model.keyAt (pos) < 0) ed.addKey (pos);
}

//==============================================================================
void WtPreview::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScreen (g, r);
    if (const auto* t = ed.proc.tableForOsc (ed.osc))
        drawWavetable3D (g, r.reduced (8.0f, 14.0f), *t, (float) ed.sel / (float) (F - 1), 1.0f, 40);
    g.setFont (font (12.0f, true));
    g.setColour (col::dim);
    g.drawText (U ("LO QUE SUENA"), getLocalBounds().reduced (12, 8), juce::Justification::topLeft, false);
}

//==============================================================================
WtEditor::WtEditor (ReggaeluxProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    addAndMakeVisible (canvas);
    addAndMakeVisible (timeline);
    addAndMakeVisible (preview);

    for (auto* b : { &drawTab, &harmTab })
    {
        b->setClickingTogglesState (false);
        addAndMakeVisible (b);
    }
    drawTab.onClick = [this] { canvas.harmonics = false; refreshAll(); };
    harmTab.onClick = [this] { canvas.harmonics = true; refreshAll(); };

    undoBtn.onClick = [this] { undo(); };
    redoBtn.onClick = [this] { redo(); };
    closeBtn.setColour (juce::TextButton::buttonOnColourId, col::pink);
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    importBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Importar wavetable", ReggaeluxProcessor::userWavetableFolder(),
                                                       "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (! f.existsAsFile()) return;
                                  pushUndo();
                                  if (proc.importWavetable (osc, f)) loadFromProcessor();
                              });
    };
    exportBtn.onClick = [this]
    {
        auto dir = ReggaeluxProcessor::userWavetableFolder();
        dir.createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Exportar wavetable (.wav)",
                                                       dir.getChildFile (juce::File::createLegalFileName (model.name) + ".wav"), "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == juce::File()) return;
                                  if (! f.hasFileExtension ("wav")) f = f.withFileExtension ("wav");
                                  proc.exportWavetable (osc, f);
                              });
    };
    for (auto* b : { &undoBtn, &redoBtn, &importBtn, &exportBtn, &closeBtn, &addBtn, &delBtn, &spreadBtn })
        addAndMakeVisible (b);
    addBtn.onClick = [this] { addKey (sel); };
    delBtn.onClick = [this] { removeKey (sel); };
    spreadBtn.onClick = [this] { spread(); };

    interpBox.addItem ("CROSSFADE", 1);
    interpBox.addItem ("MORPH ESPECTRAL", 2);
    interpBox.setJustificationType (juce::Justification::centred);
    interpBox.onChange = [this]
    {
        const int v = interpBox.getSelectedId() - 1;
        if (v >= 0 && v != model.interp) { pushUndo(); model.interp = v; commit(); }
    };
    addAndMakeVisible (interpBox);

    nameBox.setFont (font (15.0f, true));
    nameBox.setJustification (juce::Justification::centredLeft);
    nameBox.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff050a16));
    nameBox.setColour (juce::TextEditor::outlineColourId, col::blue.withAlpha (0.6f));
    nameBox.setColour (juce::TextEditor::focusedOutlineColourId, col::cyan);
    nameBox.setColour (juce::TextEditor::textColourId, col::text);
    nameBox.setInputRestrictions (32);
    auto applyName = [this]
    {
        const auto n = nameBox.getText().trim().toUpperCase();
        if (n.isNotEmpty() && n != model.name) { model.name = n; commit(); }
        nameBox.setText (model.name, false);
    };
    nameBox.onReturnKey = applyName;
    nameBox.onFocusLost = applyName;
    addAndMakeVisible (nameBox);

    const char* shapes[] = { "SENO", "TRIÁNGULO", "SIERRA", "CUADRADA", "PULSO", "RUIDO" };
    for (int i = 0; i < 6; ++i)
    {
        auto* b = shapeBtns.add (new juce::TextButton (U (shapes[i])));
        b->onClick = [this, i] { applyShape (i); };
        addAndMakeVisible (b);
    }
    const char* ops[] = { "NORMALIZAR", "SUAVIZAR", "INVERTIR", "ESPEJO", "DOBLAR", "SATURAR" };
    for (int i = 0; i < 6; ++i)
    {
        auto* b = opBtns.add (new juce::TextButton (U (ops[i])));
        b->setColour (juce::TextButton::buttonOnColourId, col::pink);
        b->onClick = [this, i] { applyOp (i); };
        addAndMakeVisible (b);
    }
    startTimerHz (15);
}

void WtEditor::open (int o)
{
    osc = o;
    undoStack.clear();
    redoStack.clear();
    lastWtIdx = -1;
    loadFromProcessor();
    const float pos = proc.apvts.getRawParameterValue ("o" + juce::String (o + 1) + "_pos")->load();
    sel = juce::jlimit (0, F - 1, juce::roundToInt (pos * (F - 1)));
    refreshAll();
}

void WtEditor::loadFromProcessor()
{
    const int idx = (int) proc.apvts.getRawParameterValue ("o" + juce::String (osc + 1) + "_wt")->load();
    lastWtIdx = idx;
    lastGen = proc.modelGeneration (osc);
    if (idx == rx::customTableIndex && proc.hasWavetableModel (osc))
        model = proc.getWavetableModel (osc);
    else if (const auto* t = proc.tableForOsc (osc))
        model = WtModel::fromTable (*t);   // copia editable de la tabla de fábrica (se aplica al primer cambio)
    if (model.empty()) model = WtModel::fromTable (*proc.tableForOsc (osc));
    refreshAll();
}

void WtEditor::refreshAll()
{
    interpBox.setSelectedId (model.interp + 1, juce::dontSendNotification);
    if (! nameBox.hasKeyboardFocus (true)) nameBox.setText (model.name, false);
    drawTab.setToggleState (! canvas.harmonics, juce::dontSendNotification);
    harmTab.setToggleState (canvas.harmonics, juce::dontSendNotification);
    undoBtn.setEnabled (! undoStack.empty());
    redoBtn.setEnabled (! redoStack.empty());
    delBtn.setEnabled (selectedKey() >= 0 && model.keys.size() > 1);
    addBtn.setEnabled (selectedKey() < 0);
    canvas.repaint();
    timeline.repaint();
    preview.repaint();
    repaint();
}

void WtEditor::timerCallback()
{
    const int idx = (int) proc.apvts.getRawParameterValue ("o" + juce::String (osc + 1) + "_wt")->load();
    if (idx != lastWtIdx || proc.modelGeneration (osc) != lastGen)
        loadFromProcessor();   // cambió el preset o la tabla desde fuera
    const int ver = proc.tableVersion (osc);
    if (ver != lastVer) { lastVer = ver; preview.repaint(); }
}

rx::WtKey& WtEditor::ensureKey()
{
    int k = selectedKey();
    if (k < 0)
    {
        rx::WtKey key;
        key.pos = sel;
        key.wave = model.waveAt (sel);
        model.keys.push_back (std::move (key));
        model.sort();
        k = selectedKey();
    }
    return model.keys[(size_t) k];
}

void WtEditor::pushUndo()
{
    undoStack.push_back (model);
    if (undoStack.size() > 40) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void WtEditor::commit()
{
    lastGen = proc.setWavetableModel (osc, model);
    lastWtIdx = rx::customTableIndex;
}

void WtEditor::undo()
{
    if (undoStack.empty()) return;
    redoStack.push_back (model);
    model = std::move (undoStack.back());
    undoStack.pop_back();
    commit();
    refreshAll();
}

void WtEditor::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (model);
    model = std::move (redoStack.back());
    redoStack.pop_back();
    commit();
    refreshAll();
}

void WtEditor::select (int pos)
{
    sel = juce::jlimit (0, F - 1, pos);
    // para escuchar lo que se edita
    proc.setParam ("o" + juce::String (osc + 1) + "_pos", (float) sel / (float) (F - 1));
    refreshAll();
}

void WtEditor::moveKey (int key, int newPos)
{
    model.keys[(size_t) key].pos = newPos;
    model.sort();
    sel = newPos;
    refreshAll();
}

void WtEditor::addKey (int pos)
{
    if (model.keyAt (pos) >= 0) return;
    pushUndo();
    sel = pos;
    ensureKey();
    commit();
    refreshAll();
}

void WtEditor::removeKey (int pos)
{
    const int k = model.keyAt (pos);
    if (k < 0 || model.keys.size() <= 1) return;
    pushUndo();
    model.keys.erase (model.keys.begin() + k);
    commit();
    refreshAll();
}

void WtEditor::spread()
{
    const int n = (int) model.keys.size();
    if (n < 2) return;
    pushUndo();
    for (int i = 0; i < n; ++i) model.keys[(size_t) i].pos = juce::roundToInt ((double) i * (F - 1) / (n - 1));
    if (selectedKey() < 0) sel = model.keys.back().pos;
    commit();
    refreshAll();
}

void WtEditor::applyShape (int which)
{
    pushUndo();
    auto& w = ensureKey().wave;
    juce::Random rnd;
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    for (int n = 0; n < N; ++n)
    {
        const float p = (float) n / (float) N;
        float v = 0.0f;
        switch (which)
        {
            case 0: v = std::sin (twoPi * p); break;
            case 1: v = 1.0f - 4.0f * std::abs (std::fmod (p + 0.25f, 1.0f) - 0.5f); break;
            case 2: v = 2.0f * p - 1.0f; break;
            case 3: v = p < 0.5f ? 1.0f : -1.0f; break;
            case 4: v = p < 0.2f ? 1.0f : -1.0f; break;
            default: v = rnd.nextFloat() * 2.0f - 1.0f; break;
        }
        w[(size_t) n] = v;
    }
    commit();
    refreshAll();
}

void WtEditor::applyOp (int which)
{
    pushUndo();
    auto& w = ensureKey().wave;
    switch (which)
    {
        case 0:   // normalizar (quita DC)
        {
            double mean = 0.0;
            for (float v : w) mean += v;
            mean /= N;
            float peak = 1.0e-9f;
            for (auto& v : w) { v -= (float) mean; peak = juce::jmax (peak, std::abs (v)); }
            for (auto& v : w) v /= peak;
            break;
        }
        case 1:   // suavizar: promedio circular
        {
            for (int pass = 0; pass < 2; ++pass)
            {
                std::vector<float> src = w;
                constexpr int R = 12;
                double acc = 0.0;
                for (int i = -R; i <= R; ++i) acc += src[(size_t) ((i + N) % N)];
                for (int n = 0; n < N; ++n)
                {
                    w[(size_t) n] = (float) (acc / (2 * R + 1));
                    acc += src[(size_t) ((n + R + 1) % N)] - src[(size_t) ((n - R + N) % N)];
                }
            }
            break;
        }
        case 2: for (auto& v : w) v = -v; break;
        case 3: std::reverse (w.begin(), w.end()); break;
        case 4:
        {
            std::vector<float> src = w;
            for (int n = 0; n < N; ++n) w[(size_t) n] = src[(size_t) ((2 * n) % N)];
            break;
        }
        default:
        {
            const float k = 2.5f, norm = 1.0f / std::tanh (k);
            for (auto& v : w) v = std::tanh (k * v) * norm;
            break;
        }
    }
    commit();
    refreshAll();
}

bool WtEditor::keyPressed (const juce::KeyPress& k)
{
    const auto cmd = juce::ModifierKeys::commandModifier;
    if (k == juce::KeyPress ('z', cmd, 0)) { undo(); return true; }
    if (k == juce::KeyPress ('z', cmd | juce::ModifierKeys::shiftModifier, 0)) { redo(); return true; }
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { removeKey (sel); return true; }
    if (k == juce::KeyPress::leftKey)  { select (sel - 1); return true; }
    if (k == juce::KeyPress::rightKey) { select (sel + 1); return true; }
    if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    return false;
}

void WtEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xf2030712));
    drawPanel (g, getLocalBounds().reduced (4));
    g.setFont (font (20.0f, true, true));
    sectionTitle (g, "EDITOR DE WAVETABLE", { 22, 12, 300, 30 });
    g.setFont (font (15.0f, true));
    g.setColour (col::cyan);
    g.drawText ("OSC " + juce::String (osc + 1), 300, 12, 70, 30, juce::Justification::centredLeft, false);
    g.setColour (col::dim);
    g.setFont (font (12.0f, true));
    g.drawText ("NOMBRE", 372, 12, 60, 30, juce::Justification::centredRight, false);

    g.drawText (rx::U ("INTERPOLACIÓN"), 908, 330, 200, 18, juce::Justification::centredLeft, false);
    g.drawText ("KEYFRAMES: " + juce::String ((int) model.keys.size()) + " / 64", 1170, 330, 200, 18, juce::Justification::centredRight, false);
    g.setFont (font (11.0f, false));
    g.drawFittedText (rx::U ("Clic en la línea de tiempo para elegir posición (la oyes en vivo). "
                             "Doble clic crea un keyframe; arrástralo para moverlo; clic derecho para duplicar o borrar. "
                             "⌘Z deshace."),
                      juce::Rectangle<int> (908, 414, 470, 46), juce::Justification::topLeft, 3);
}

void WtEditor::resized()
{
    nameBox.setBounds (440, 14, 240, 28);
    int x = getWidth() - 20;
    for (auto* b : { &closeBtn, &exportBtn, &importBtn, &redoBtn, &undoBtn })
    {
        const int w = b == &closeBtn ? 90 : (b == &exportBtn || b == &importBtn ? 128 : 100);
        x -= w;
        b->setBounds (x, 12, w, 32);
        x -= 8;
    }

    drawTab.setBounds (20, 56, 120, 30);
    harmTab.setBounds (146, 56, 120, 30);
    canvas.setBounds (20, 92, 872, 300);

    const int bw = 878 / 6;
    for (int i = 0; i < 6; ++i)
    {
        shapeBtns[i]->setBounds (20 + i * bw, 398, bw - 6, 28);
        opBtns[i]->setBounds (20 + i * bw, 430, bw - 6, 28);
    }

    preview.setBounds (904, 56, 476, 266);
    interpBox.setBounds (904, 350, 220, 28);
    addBtn.setBounds (1132, 350, 118, 28);
    spreadBtn.setBounds (1258, 350, 122, 28);
    delBtn.setBounds (1132, 382, 248, 28);

    timeline.setBounds (20, 466, getWidth() - 40, getHeight() - 486);
}
} // namespace ui
