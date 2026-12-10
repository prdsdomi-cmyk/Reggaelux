#include "Pages.h"

namespace ui
{
namespace
{
using rx::U;

void rowOfKnobs (std::vector<KnobPtr>& ks, juce::Rectangle<int> area, int maxW = 1000)
{
    if (ks.empty()) return;
    const int w = juce::jmin (maxW, area.getWidth() / (int) ks.size());
    auto row = area.withSizeKeepingCentre (w * (int) ks.size(), area.getHeight());
    for (auto& k : ks) k->setBounds (row.removeFromLeft (w));
}

void hint (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j = juce::Justification::centredRight)
{
    g.setFont (font (9.5f, false));
    g.setColour (col::dim);
    g.drawText (t, r, j, false);
}

juce::String paramText (ReggaeluxProcessor& p, const juce::String& id)
{
    if (auto* prm = p.apvts.getParameter (id)) return prm->getCurrentValueAsText();
    return {};
}

const char* audioPattern = "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg";
}

//==============================================================================
OscPanel::OscPanel (ReggaeluxProcessor& p, int o)
    : proc (p), osc (o), view (p, o),
      wt (p, "o" + juce::String (o + 1) + "_wt"), dest (p, "o" + juce::String (o + 1) + "_dest")
{
    const auto px = "o" + juce::String (o + 1) + "_";
    powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, px + "on", power);
    power.setTooltip (U ("Encender / apagar el oscilador"));
    addAndMakeVisible (power);
    addAndMakeVisible (view);

    wt.addExtra (U ("IMPORTAR WAV…"), 1000);
    wt.onExtra = [this] (int)
    {
        chooser = std::make_unique<juce::FileChooser> ("Importar wavetable (.wav)", juce::File(), audioPattern);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile()) proc.importWavetable (osc, f);
                              });
    };
    addAndMakeVisible (wt);
    dest.setTooltip (U ("A qué filtro va este oscilador"));
    addAndMakeVisible (dest);
    edit.setTooltip (U ("Abrir el editor de wavetable"));
    edit.onClick = [this] { if (auto* host = findParentComponentOfClass<WtEditHost>()) host->openWavetableEditor (osc); };
    addAndMakeVisible (edit);

    struct Def { const char* id; const char* label; };
    const Def defs[] = { { "pos", "POSICIÓN" }, { "lvl", "NIVEL" }, { "pan", "PAN" }, { "semi", "TONO" },
                         { "fine", "FINO" }, { "uni", "UNISON" }, { "det", "DETUNE" }, { "spr", "SPREAD" } };
    for (auto& d : defs)
    {
        knobs.push_back (std::make_unique<RKnob> (p, px + d.id, U (d.label), col::light));
        addAndMakeVisible (*knobs.back());
    }
}

void OscPanel::paint (juce::Graphics& g)
{
    drawScreen (g, { 0.0f, 34.0f, (float) getWidth(), 262.0f });
}

void OscPanel::resized()
{
    const int w = getWidth();
    power.setBounds (0, 1, 26, 26);
    wt.setBounds (30, 1, 200, 26);
    edit.setBounds (236, 1, 104, 26);
    dest.setBounds (w - 150, 1, 150, 26);
    view.setBounds (6, 40, w - 12, 250);
    rowOfKnobs (knobs, { 0, 306, w, 96 });
}

//==============================================================================
void SampleView::timerCallback()
{
    const auto* s = proc.activeSamplerData();
    const int t = (int) proc.apvts.getRawParameterValue ("smp_type")->load();
    const bool o = proc.paramNorm ("smp_on") > 0.5f;
    if (s != shown || t != type || o != on) { shown = s; type = t; on = o; repaint(); }
}

void SampleView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScreen (g, r);
    auto plot = r.reduced (12.0f, 30.0f);
    type = (int) proc.apvts.getRawParameterValue ("smp_type")->load();
    on = proc.paramNorm ("smp_on") > 0.5f;
    const float a = on ? 1.0f : 0.35f;
    juce::String name, info;
    if (type >= 2)
    {
        const auto* s = proc.activeSamplerData();
        if (type == 2) name = s != nullptr ? s->name.toUpperCase() : U ("SIN MUESTRA · PULSA CARGAR…");
        else name = U (rx::sampleInfo()[type - rx::firstFactorySampleChoice].category) + U ("  ·  ") + U (rx::sampleInfo()[type - rx::firstFactorySampleChoice].name);
        if (s != nullptr && s->buf.getNumSamples() > 0)
        {
            const int n = s->buf.getNumSamples(), cols = (int) plot.getWidth();
            const float* d = s->buf.getReadPointer (0);
            float peak = 1.0e-4f;
            for (int i = 0; i < n; ++i) peak = juce::jmax (peak, std::abs (d[i]));
            if (s->loopEnd > s->loopStart)
            {
                const float x0 = plot.getX() + plot.getWidth() * (float) s->loopStart / (float) n;
                const float x1 = plot.getX() + plot.getWidth() * (float) s->loopEnd / (float) n;
                g.setColour (col::light.withAlpha (0.06f));
                g.fillRect (x0, plot.getY(), x1 - x0, plot.getHeight());
            }
            g.setColour (col::lime.withAlpha (0.85f * a));
            for (int c = 0; c < cols; ++c)
            {
                const int i0 = (int) ((juce::int64) c * n / cols), i1 = juce::jmax (i0 + 1, (int) ((juce::int64) (c + 1) * n / cols));
                float mx = 0.0f;
                for (int i = i0; i < i1; ++i) mx = juce::jmax (mx, std::abs (d[i]));
                const float h = mx / peak * plot.getHeight() * 0.48f;
                g.fillRect (plot.getX() + (float) c, plot.getCentreY() - h, 1.0f, juce::jmax (1.0f, h * 2.0f));
            }
            static const char* notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const int rn = juce::roundToInt (s->root);
            info = juce::String (s->buf.getNumSamples() / s->sr, 2) + " s  ·  RAÍZ " + notes[((rn % 12) + 12) % 12] + juce::String (rn / 12 - 1)
                 + (s->loopEnd > s->loopStart ? "  ·  LOOP" : "");
        }
        else if (type > 2) info = "PREPARANDO…";
    }
    else
    {
        name = type == 1 ? "RUIDO ROSA" : "RUIDO BLANCO";
        juce::Random rnd (7);
        float prev = 0.0f;
        g.setColour (col::light.withAlpha (0.45f * a));
        for (int c = 0; c < (int) plot.getWidth(); c += 2)
        {
            float v = rnd.nextFloat() * 2.0f - 1.0f;
            if (type == 1) v = prev = prev * 0.6f + v * 0.4f;
            const float h = std::abs (v) * plot.getHeight() * (type == 1 ? 0.8f : 0.42f);
            g.fillRect (plot.getX() + (float) c, plot.getCentreY() - h, 1.0f, juce::jmax (1.0f, h * 2.0f));
        }
    }
    g.setFont (font (11.0f));
    g.setColour (col::light.withAlpha (0.8f * a));
    g.drawText (name, r.reduced (12.0f, 8.0f).removeFromTop (16.0f).toNearestInt(), juce::Justification::centredLeft, true);
    g.setFont (monoFont (9.5f));
    g.setColour (col::dim);
    g.drawText (info, r.reduced (12.0f, 8.0f).removeFromBottom (14.0f).toNearestInt(), juce::Justification::centredRight, true);
}

SamplerPanel::SamplerPanel (ReggaeluxProcessor& p) : proc (p), type (p, "smp_type"), dest (p, "smp_dest"), view (p)
{
    powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "smp_on", power);
    loopAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "smp_loop", loop);
    addAndMakeVisible (power);
    addAndMakeVisible (loop);
    addAndMakeVisible (type);
    addAndMakeVisible (dest);
    addAndMakeVisible (view);
    load.setButtonText (U ("CARGAR…"));
    load.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Cargar muestra", juce::File(), audioPattern);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile()) proc.loadSample (f);
                              });
    };
    addAndMakeVisible (load);
    keyAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "smp_key", key);
    key.setTooltip (U ("Encendido: la muestra sigue la nota que tocas. Apagado: suena siempre igual (percusión, FX)."));
    addAndMakeVisible (key);
    oneShotAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "smp_1shot", oneShot);
    oneShot.setTooltip (U ("La muestra suena entera aunque sueltes la tecla"));
    addAndMakeVisible (oneShot);
    const std::pair<const char*, const char*> defs[] = { { "smp_lvl", "NIVEL" }, { "smp_pan", "PAN" }, { "smp_tune", "TONO" }, { "smp_start", "INICIO" } };
    for (auto& d : defs)
    {
        knobs.push_back (std::make_unique<RKnob> (p, d.first, d.second, col::light));
        addAndMakeVisible (*knobs.back());
    }
    startTimerHz (2);
    timerCallback();
}

void SamplerPanel::timerCallback()
{
    const auto n = proc.sampleName();
    load.setButtonText (n.isEmpty() ? U ("CARGAR…") : n.toUpperCase());
}

void SamplerPanel::paint (juce::Graphics&) {}

void SamplerPanel::resized()
{
    const int w = getWidth();
    power.setBounds (0, 1, 26, 26);
    type.setBounds (30, 1, 180, 26);
    load.setBounds (216, 1, 176, 26);
    dest.setBounds (w - 150, 1, 150, 26);
    view.setBounds (0, 34, w, 262);
    rowOfKnobs (knobs, { 0, 306, 300, 96 });
    loop.setBounds (330, 316, 90, 26);
    oneShot.setBounds (430, 316, 110, 26);
    key.setBounds (330, 350, 160, 26);
}

//==============================================================================
SourceSummary::SourceSummary (ReggaeluxProcessor& p, int i) : proc (p), index (i)
{
    powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, index < 3 ? "o" + juce::String (index + 1) + "_on" : juce::String ("smp_on"), power);
    addAndMakeVisible (power);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (4);
}

void SourceSummary::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (isMouseOver (true) ? col::raised.brighter (0.05f) : col::raised);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (col::gray);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    const bool on = power.getToggleState();
    const juce::String px = index < 3 ? "o" + juce::String (index + 1) + "_" : juce::String ("smp_");
    juce::String info;
    if (! on) info = "apagado";
    else if (index < 3) info = paramText (proc, px + "wt");
    else info = (int) proc.apvts.getRawParameterValue ("smp_type")->load() == 2 && proc.sampleName().isNotEmpty()
                    ? proc.sampleName().toUpperCase() : paramText (proc, "smp_type");

    g.setFont (font (11.5f));
    g.setColour (on ? col::light : col::dim);
    g.drawText (index < 3 ? "OSC " + juce::String (index + 1) : juce::String ("SAMPLER"), 34, 0, 70, getHeight(), juce::Justification::centredLeft);
    g.setFont (font (11.0f, false));
    g.setColour (on ? col::light.withAlpha (0.7f) : col::dim);
    g.drawText (info, 104, 0, getWidth() - 230, getHeight(), juce::Justification::centredLeft, true);
    g.setFont (monoFont (10.0f));
    g.setColour (col::dim);
    g.drawText (paramText (proc, px + "dest"), getWidth() - 124, 0, 112, getHeight(), juce::Justification::centredRight, true);
}

void SourceSummary::resized() { power.setBounds (5, (getHeight() - 24) / 2, 24, 24); }

void SourceSummary::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasClicked() && onSelect) onSelect();
}

OscSection::OscSection (ReggaeluxProcessor& p) : sampler (p)
{
    for (int o = 0; o < rx::numOsc; ++o) addChildComponent (oscs.add (new OscPanel (p, o)));
    addChildComponent (sampler);
    const char* names[] = { "OSC 1", "OSC 2", "OSC 3", "SAMPLER" };
    for (int i = 0; i < 4; ++i)
    {
        auto* t = tabs.add (new TabButton (names[i]));
        t->onClick = [this, i] { select (i); };
        addAndMakeVisible (t);
        auto* s = summaries.add (new SourceSummary (p, i));
        s->onSelect = [this, i] { select (i); };
        addChildComponent (s);
    }
    select (0);
}

void OscSection::select (int i)
{
    current = i;
    for (int k = 0; k < 4; ++k)
    {
        tabs[k]->setToggleState (k == i, juce::dontSendNotification);
        summaries[k]->setVisible (k != i);
    }
    for (int o = 0; o < oscs.size(); ++o) oscs[o]->setVisible (o == i);
    sampler.setVisible (i == 3);
    resized();
}

void OscSection::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds());
    sectionTitle (g, "OSCILADORES", { 16, 8, 200, 26 });
    g.setColour (col::gray);
    g.drawHorizontalLine (452, 16.0f, (float) getWidth() - 16.0f);
}

void OscSection::resized()
{
    const int w = getWidth();
    int x = w - 12;
    for (int i = 3; i >= 0; --i)
    {
        const int tw = i == 3 ? 80 : 62;
        x -= tw;
        tabs[i]->setBounds (x, 8, tw, 26);
        x -= 4;
    }
    const juce::Rectangle<int> area (16, 42, w - 32, 404);
    for (auto* o : oscs) o->setBounds (area);
    sampler.setBounds (area);
    int y = 462;
    for (int k = 0; k < 4; ++k)
        if (k != current) { summaries[k]->setBounds (16, y, w - 32, 30); y += 34; }
}

//==============================================================================
FilterPanel::FilterPanel (ReggaeluxProcessor& p, int f)
    : filter (f), type (p, "f" + juce::String (f + 1) + "_type"), view (p, f)
{
    const auto px = "f" + juce::String (f + 1) + "_";
    powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, px + "on", power);
    addAndMakeVisible (power);
    addAndMakeVisible (type);
    addAndMakeVisible (view);
    const std::pair<const char*, const char*> defs[] = { { "cut", "CUTOFF" }, { "res", "RES" }, { "drv", "DRIVE" }, { "mix", "MIX" }, { "kt", "KEYTRACK" } };
    for (auto& d : defs)
    {
        knobs.push_back (std::make_unique<RKnob> (p, px + d.first, d.second, col::light));
        addAndMakeVisible (*knobs.back());
    }
}

void FilterPanel::resized()
{
    const int w = getWidth();
    power.setBounds (0, 1, 26, 26);
    type.setBounds (30, 1, 200, 26);
    view.setBounds (0, 34, w, 106);
    rowOfKnobs (knobs, { 0, 146, w, 96 }, 96);
}

FilterSection::FilterSection (ReggaeluxProcessor& p) : route (p, "f_route")
{
    for (int f = 0; f < rx::numFilters; ++f)
    {
        addChildComponent (filters.add (new FilterPanel (p, f)));
        auto* t = tabs.add (new TabButton ("FILTRO " + juce::String (f + 1)));
        t->onClick = [this, f] { select (f); };
        addAndMakeVisible (t);
    }
    route.setTooltip (U ("PARALELO: cada oscilador va a su filtro. SERIE: filtro 1 → filtro 2."));
    addAndMakeVisible (route);
    select (0);
}

void FilterSection::select (int f)
{
    for (int i = 0; i < filters.size(); ++i)
    {
        filters[i]->setVisible (i == f);
        tabs[i]->setToggleState (i == f, juce::dontSendNotification);
    }
}

void FilterSection::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds());
    sectionTitle (g, "FILTROS", { 16, 8, 120, 26 });
    hint (g, "RUTEO", { getWidth() - 200, 8, 62, 26 });
}

void FilterSection::resized()
{
    const int w = getWidth();
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (112 + i * 90, 8, 86, 26);
    route.setBounds (w - 132, 8, 120, 26);
    for (auto* f : filters) f->setBounds (16, 42, w - 32, 242);
}

//==============================================================================
EnvPanel::EnvPanel (ReggaeluxProcessor& p) : view (p)
{
    addAndMakeVisible (view);
    const char* labels[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
    const char* ids[] = { "a", "d", "s", "r" };
    for (int i = 0; i < 4; ++i)
    {
        knobs.push_back (std::make_unique<RKnob> (p, juce::String ("e1_") + ids[i], labels[i], col::lime));
        addAndMakeVisible (*knobs.back());
    }
    select (0);
}

void EnvPanel::select (int e)
{
    const char* labels[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
    const char* ids[] = { "a", "d", "s", "r" };
    for (int i = 0; i < 4; ++i)
        knobs[(size_t) i]->setParam ("e" + juce::String (e + 1) + "_" + ids[i], labels[i]);
    view.setEnv (e);
}

void EnvPanel::resized()
{
    view.setBounds (0, 0, 290, getHeight());
    const int cw = (getWidth() - 300) / 2, ch = getHeight() / 2;
    for (int i = 0; i < 4; ++i)
        knobs[(size_t) i]->setBounds (300 + (i % 2) * cw, (i / 2) * ch, cw, ch);
}

LfoPanel::LfoPanel (ReggaeluxProcessor& p)
    : shape (p, "l1_shape"), sync (p, "l1_sync"), mode (p, "l1_mode"), view (p)
{
    shape.setTooltip ("Forma");
    sync.setTooltip (U ("Velocidad libre (Hz) o sincronizada al tempo"));
    mode.setTooltip (U ("RETRIGGER: reinicia con cada nota. LIBRE: corre siempre."));
    addAndMakeVisible (shape);
    addAndMakeVisible (sync);
    addAndMakeVisible (mode);
    addAndMakeVisible (view);
    const char* labels[] = { "RATE", "SMOOTH", "DELAY" };
    const char* ids[] = { "rate", "smooth", "delay" };
    for (int i = 0; i < 3; ++i)
    {
        knobs.push_back (std::make_unique<RKnob> (p, juce::String ("l1_") + ids[i], labels[i], col::lime));
        addAndMakeVisible (*knobs.back());
    }
    select (0);
}

void LfoPanel::select (int l)
{
    const auto px = "l" + juce::String (l + 1) + "_";
    shape.setParam (px + "shape");
    sync.setParam (px + "sync");
    mode.setParam (px + "mode");
    const char* labels[] = { "RATE", "SMOOTH", "DELAY" };
    const char* ids[] = { "rate", "smooth", "delay" };
    for (int i = 0; i < 3; ++i) knobs[(size_t) i]->setParam (px + ids[i], labels[i]);
    view.setLfo (l);
}

void LfoPanel::paint (juce::Graphics& g)
{
    const char* names[] = { "FORMA", "SYNC", "MODO" };
    for (int i = 0; i < 3; ++i) hint (g, names[i], { 300, i * 32, 46, 26 }, juce::Justification::centredLeft);
}

void LfoPanel::resized()
{
    view.setBounds (0, 0, 290, getHeight());
    shape.setBounds (348, 0, getWidth() - 348, 26);
    sync.setBounds (348, 32, getWidth() - 348, 26);
    mode.setBounds (348, 64, getWidth() - 348, 26);
    rowOfKnobs (knobs, { 300, 100, getWidth() - 300, getHeight() - 100 });
}

ModSection::ModSection (ReggaeluxProcessor& p) : env (p), lfo (p)
{
    for (int i = 0; i < rx::numEnv + rx::numLfo; ++i)
    {
        const bool isEnv = i < rx::numEnv;
        const int n = isEnv ? i : i - rx::numEnv;
        auto* b = tabs.add (new SourceButton ((isEnv ? "ENV " : "LFO ") + juce::String (n + 1), isEnv ? rx::sEnv1 + n : rx::sLfo1 + n));
        b->getProperties().set ("tab", true);
        b->setTooltip (U ("Clic para editar. Arrástrala sobre una perilla para modularla."));
        b->onClick = [this, i] { select (i); };
        addAndMakeVisible (b);
    }
    addAndMakeVisible (env);
    addChildComponent (lfo);
    select (0);
}

void ModSection::select (int i)
{
    current = i;
    for (int k = 0; k < tabs.size(); ++k) tabs[k]->setToggleState (k == i, juce::dontSendNotification);
    const bool isEnv = i < rx::numEnv;
    env.setVisible (isEnv);
    lfo.setVisible (! isEnv);
    if (isEnv) env.select (i); else lfo.select (i - rx::numEnv);
    repaint();
}

void ModSection::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds());
    hint (g, current == 0 ? U ("ENV 1 = AMPLITUD") : U ("ARRÁSTRALA A UNA PERILLA"), { 392, 8, getWidth() - 404, 26 });
}

void ModSection::resized()
{
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (12 + i * 62, 8, 58, 26);
    const juce::Rectangle<int> area (16, 44, getWidth() - 32, getHeight() - 56);
    env.setBounds (area);
    lfo.setBounds (area);
}

//==============================================================================
void SourceRow::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (over ? col::raised.brighter (0.06f) : col::raised);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (col::gray);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    g.setColour (dot);
    g.fillEllipse (10.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f);
    g.setFont (font (11.0f));
    g.setColour (col::light);
    g.drawText (getButtonText(), 24, 0, getWidth() - 90, getHeight(), juce::Justification::centredLeft);

    int count = 0;
    for (int s = 0; s < rx::numSlots; ++s)
        if ((int) proc.apvts.getRawParameterValue (rx::slotId (s, "src"))->load() == source
            && (int) proc.apvts.getRawParameterValue (rx::slotId (s, "dst"))->load() > 0)
            ++count;
    if (count > 0)
    {
        g.setFont (monoFont (9.5f));
        g.setColour (col::dim);
        g.drawText (juce::String (count) + " dest.", getWidth() - 70, 0, 60, getHeight(), juce::Justification::centredRight);
    }
}

ModSidebar::ModSidebar (ReggaeluxProcessor& p)
{
    struct R { const char* name; int src; juce::Colour c; };
    const R defs[] = { { "ENV 1", rx::sEnv1, col::lime }, { "ENV 2", rx::sEnv2, col::lime }, { "ENV 3", rx::sEnv3, col::lime },
                       { "LFO 1", rx::sLfo1, col::light }, { "LFO 2", rx::sLfo2, col::light }, { "LFO 3", rx::sLfo3, col::light },
                       { "VELOCIDAD", rx::sVel, col::dim }, { "NOTA", rx::sNote, col::dim }, { "ALEATORIO", rx::sRand, col::dim },
                       { "PRESIÓN", rx::sPress, col::dim }, { "MOD WHEEL", rx::sModW, col::dim } };
    for (auto& d : defs)
    {
        auto* r = rows.add (new SourceRow (p, U (d.name), d.src, d.c));
        r->setTooltip (U ("Arrástralo sobre una perilla para modularla"));
        r->setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        addAndMakeVisible (r);
    }
    static const char* macroNames[] = { "BRILLO", "ESPACIO", "SUCIO", "MOVIMIENTO" };
    for (int m = 0; m < rx::numMacros; ++m)
    {
        macros.push_back (std::make_unique<RKnob> (p, "macro" + juce::String (m + 1), macroNames[m], col::lime, rx::sMacro1 + m));
        addAndMakeVisible (*macros.back());
    }
    startTimerHz (3);
}

void ModSidebar::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds());
    sectionTitle (g, U ("MODULACIÓN"), { 14, 8, 160, 26 });
    hint (g, U ("arrastra →"), { getWidth() - 90, 8, 76, 26 });
    g.setColour (col::gray);
    g.drawHorizontalLine (346, 14.0f, (float) getWidth() - 14.0f);
    sectionTitle (g, "MACROS", { 14, 352, 160, 26 });
}

void ModSidebar::resized()
{
    for (int i = 0; i < rows.size(); ++i) rows[i]->setBounds (10, 40 + i * 27, getWidth() - 20, 24);
    const int cw = (getWidth() - 20) / 2, ch = (getHeight() - 386) / 2;
    for (int m = 0; m < (int) macros.size(); ++m)
        macros[(size_t) m]->setBounds (10 + (m % 2) * cw, 382 + (m / 2) * ch, cw, ch);
}

//==============================================================================
ArpStrip::ArpStrip (ReggaeluxProcessor& p) : proc (p), mode (p, "arp_mode"), rate (p, "arp_rate"), rhythm (p, "arp_rhythm")
{
    onAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "arp_on", on);
    latchAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "arp_latch", latch);
    on.setTooltip ("Encender el arpegiador");
    latch.setTooltip (U ("Mantiene el acorde al soltar las teclas"));
    mode.setTooltip ("Modo");
    rate.setTooltip ("Velocidad");
    rhythm.setTooltip (U ("Ritmo: qué pasos de la semicorchea suenan"));
    for (auto* c : { (juce::Component*) &on, (juce::Component*) &latch, (juce::Component*) &mode,
                     (juce::Component*) &rate, (juce::Component*) &rhythm })
        addAndMakeVisible (c);
    const std::tuple<const char*, const char*, juce::Colour> defs[] = { { "arp_oct", "OCTAVAS", col::lime }, { "arp_gate", "GATE", col::lime },
                                                                         { "arp_swing", "SWING", col::lime }, { "voices", "VOCES", col::light },
                                                                         { "glide", "GLIDE", col::light } };
    for (auto& [id, name, c] : defs)
    {
        knobs.push_back (std::make_unique<RKnob> (p, id, name, c));
        knobs.back()->setCompact (true);
        addAndMakeVisible (*knobs.back());
    }
    startTimerHz (30);
}

juce::Rectangle<float> ArpStrip::stepRect (int i) const
{
    return { 884.0f + (float) i * 17.5f, (float) getHeight() * 0.5f - 8.0f, 14.0f, 16.0f };
}

void ArpStrip::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds());
    sectionTitle (g, "ARP", { 42, 0, 50, getHeight() });
    g.setColour (col::gray);
    for (int x : { 872, 1166 }) g.drawVerticalLine (x, 12.0f, (float) getHeight() - 12.0f);

    const int rh = (int) proc.apvts.getRawParameterValue ("arp_rhythm")->load();
    const bool isOn = proc.apvts.getRawParameterValue ("arp_on")->load() > 0.5f;
    const int cur = proc.arp.displayStep.load();
    for (int i = 0; i < 16; ++i)
    {
        const bool hit = rx::arpRhythmHit (rh, i);
        auto c = hit ? col::light.withAlpha (isOn ? 0.55f : 0.2f) : col::gray;
        if (isOn && i == cur) c = col::lime;
        g.setColour (c);
        g.fillRoundedRectangle (stepRect (i), 2.5f);
    }
}

void ArpStrip::resized()
{
    const int h = getHeight(), cy = (h - 26) / 2;
    on.setBounds (10, cy, 26, 26);
    mode.setBounds (92, cy, 150, 26);
    rate.setBounds (248, cy, 76, 26);
    rhythm.setBounds (330, cy, 160, 26);
    latch.setBounds (498, cy, 80, 26);
    const int xs[] = { 588, 682, 776, 1178, 1272 };
    for (size_t i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (xs[i], 8, 92, h - 16);
}

void ArpStrip::timerCallback()
{
    const int st = proc.arp.displayStep.load();
    const int rh = (int) proc.apvts.getRawParameterValue ("arp_rhythm")->load();
    const bool isOn = proc.apvts.getRawParameterValue ("arp_on")->load() > 0.5f;
    if (st != lastStep || rh != lastRhythm || isOn != lastOn)
    {
        lastStep = st; lastRhythm = rh; lastOn = isOn;
        repaint (stepRect (0).getUnion (stepRect (15)).expanded (2.0f).toNearestInt());
    }
}

//==============================================================================
SynthPage::SynthPage (ReggaeluxProcessor& p) : oscs (p), filters (p), mods (p), sidebar (p), arp (p)
{
    for (auto* c : { (juce::Component*) &oscs, (juce::Component*) &filters, (juce::Component*) &mods,
                     (juce::Component*) &sidebar, (juce::Component*) &arp })
        addAndMakeVisible (c);
}

void SynthPage::resized()
{
    oscs.setBounds (8, 0, 580, 568);
    filters.setBounds (600, 0, 532, 292);
    mods.setBounds (600, 304, 532, 264);
    sidebar.setBounds (1144, 0, 248, 568);
    arp.setBounds (8, 580, 1384, 60);
}

//==============================================================================
FxPanel::FxPanel (ReggaeluxProcessor& p, const juce::String& t, const juce::String& d, const char* onId,
                  std::vector<K> ks, const char* choiceId)
    : title (t), desc (d)
{
    powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, onId, power);
    addAndMakeVisible (power);
    for (auto& k : ks)
    {
        knobs.push_back (std::make_unique<RKnob> (p, k.id, U (k.label), col::light, 0, true));
        addAndMakeVisible (*knobs.back());
    }
    if (choiceId != nullptr)
    {
        choice = std::make_unique<ChoiceBox> (p, choiceId);
        addAndMakeVisible (*choice);
    }
}

void FxPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds(), power.getToggleState() ? col::gray.brighter (0.25f) : col::gray);
    sectionTitle (g, title, { 44, 10, getWidth() - 56, 26 });
    g.setFont (font (11.0f, false));
    g.setColour (col::dim);
    g.drawFittedText (desc, { 16, 42, getWidth() - 32, 30 }, juce::Justification::topLeft, 2);
}

void FxPanel::resized()
{
    power.setBounds (12, 10, 26, 26);
    auto area = juce::Rectangle<int> (10, 80, getWidth() - 20, getHeight() - 92);
    if (choice) choice->setBounds (area.removeFromBottom (28).reduced (20, 0));
    const int n = (int) knobs.size();
    if (n <= 3)
    {
        auto row = area.withSizeKeepingCentre (area.getWidth(), juce::jmin (area.getHeight(), 120));
        const int w = juce::jmin (84, row.getWidth() / n);
        row = row.withSizeKeepingCentre (w * n, row.getHeight());
        for (auto& k : knobs) k->setBounds (row.removeFromLeft (w));
    }
    else
    {
        const int rows = (n + 2) / 3;
        const int h = area.getHeight() / rows;
        for (int r = 0; r < rows; ++r)
        {
            auto row = area.removeFromTop (h);
            const int cnt = juce::jmin (3, n - r * 3);
            const int w = juce::jmin (84, row.getWidth() / cnt);
            row = row.withSizeKeepingCentre (w * cnt, row.getHeight());
            for (int i = 0; i < cnt; ++i) knobs[(size_t) (r * 3 + i)]->setBounds (row.removeFromLeft (w));
        }
    }
}

FxPage::FxPage (ReggaeluxProcessor& p)
{
    using K = FxPanel::K;
    auto add = [this] (FxPanel* f) { addAndMakeVisible (panels.add (f)); };
    add (new FxPanel (p, U ("DISTORSIÓN"), U ("Saturación, recorte duro, wavefolding o bitcrush."), "dist_on",
                      { K { "dist_drive", "DRIVE" }, K { "dist_mix", "MIX" } }, "dist_type"));
    add (new FxPanel (p, "COMPRESOR", U ("Aprieta el sonido para que pegue más."), "comp_on",
                      { K { "comp_thr", "UMBRAL" }, K { "comp_ratio", "RATIO" }, K { "comp_gain", "GANANCIA" } }));
    add (new FxPanel (p, "EQ", U ("Graves 120 Hz, medios 1.2 kHz, agudos 8 kHz."), "eq_on",
                      { K { "eq_low", "GRAVES" }, K { "eq_mid", "MEDIOS" }, K { "eq_high", "AGUDOS" } }));
    add (new FxPanel (p, "EXPANDER", U ("Baja lo que queda por debajo del umbral: sonido más seco."), "exp_on",
                      { K { "exp_thr", "UMBRAL" }, K { "exp_ratio", "RATIO" } }));
    add (new FxPanel (p, "DEMBOW", U ("Bombea el volumen con el patrón del bombo y la caja, a tempo."), "dem_on",
                      { K { "dem_amt", "CANTIDAD" } }));
    add (new FxPanel (p, "CHORUS", U ("Ensancha y engorda con copias desafinadas."), "cho_on",
                      { K { "cho_mix", "MIX" }, K { "cho_rate", "RATE" }, K { "cho_depth", "DEPTH" } }));
    add (new FxPanel (p, "FLANGER", U ("Barrido metálico tipo avión."), "fla_on",
                      { K { "fla_mix", "MIX" }, K { "fla_rate", "RATE" }, K { "fla_fb", "FEEDBACK" } }));
    add (new FxPanel (p, "PHASER", U ("Movimiento suave de fase."), "pha_on",
                      { K { "pha_mix", "MIX" }, K { "pha_rate", "RATE" }, K { "pha_fb", "FEEDBACK" } }));
    add (new FxPanel (p, "DELAY", U ("Eco ping-pong sincronizado al tempo."), "dly_on",
                      { K { "dly_mix", "MIX" }, K { "dly_fb", "FEEDBACK" } }, "dly_time"));
    add (new FxPanel (p, "REVERB", U ("Espacio y cola."), "rev_on",
                      { K { "rev_mix", "MIX" }, K { "rev_size", "TAMAÑO" }, K { "rev_damp", "DAMPING" } }));
}

void FxPage::resized()
{
    for (int i = 0; i < panels.size(); ++i)
        panels[i]->setBounds (8 + (i % 5) * 278, (i / 5) * 324, 270, 316);
}

//==============================================================================
MatrixRow::MatrixRow (ReggaeluxProcessor& p, int s)
    : proc (p), slot (s), src (p, rx::slotId (s, "src")), dst (p, rx::slotId (s, "dst"))
{
    addAndMakeVisible (src);
    addAndMakeVisible (dst);
    amt.setSliderStyle (juce::Slider::LinearHorizontal);
    amt.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    amt.setColour (juce::Slider::trackColourId, col::lime);
    amt.onValueChange = [this] { value.setText ((amt.getValue() >= 0 ? "+" : "") + juce::String (juce::roundToInt (amt.getValue() * 100)) + "%", juce::dontSendNotification); };
    amtAtt = std::make_unique<APVTS::SliderAttachment> (p.apvts, rx::slotId (s, "amt"), amt);
    amt.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (amt);
    value.setFont (monoFont (11.5f));
    value.setColour (juce::Label::textColourId, col::lime);
    value.setJustificationType (juce::Justification::centred);
    amt.onValueChange();
    addAndMakeVisible (value);
    clear.setTooltip (U ("Quitar esta modulación"));
    clear.onClick = [this] { proc.removeModulation (slot); };
    addAndMakeVisible (clear);
}

void MatrixRow::paint (juce::Graphics& g)
{
    const bool active = src.getSelectedId() > 1 && dst.getSelectedId() > 1;
    auto r = getLocalBounds().toFloat().reduced (0.5f, 3.0f);
    g.setColour (active ? col::raised : col::dark);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (active ? col::lime.withAlpha (0.45f) : col::gray);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    g.setFont (monoFont (12.0f));
    g.setColour (active ? col::lime : col::dim);
    g.drawText (juce::String (slot + 1).paddedLeft ('0', 2), juce::Rectangle<int> (6, 0, 30, getHeight()), juce::Justification::centred, false);
    g.setColour (col::dim);
    g.drawText (U ("→"), juce::Rectangle<int> (194, 0, 22, getHeight()), juce::Justification::centred, false);
}

void MatrixRow::resized()
{
    const int h = getHeight();
    src.setBounds (40, (h - 28) / 2, 150, 28);
    dst.setBounds (218, (h - 28) / 2, 232, 28);
    amt.setBounds (458, 4, 132, h - 8);
    value.setBounds (592, 0, 50, h);
    clear.setBounds (getWidth() - 34, (h - 26) / 2, 26, 26);
}

MatrixPage::MatrixPage (ReggaeluxProcessor& p)
{
    for (int s = 0; s < rx::numSlots; ++s) addAndMakeVisible (rows.add (new MatrixRow (p, s)));
    startTimerHz (4);
}

void MatrixPage::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().reduced (8, 0));
    sectionTitle (g, U ("MATRIZ DE MODULACIÓN"), { 26, 12, 400, 26 });
    hint (g, U ("Atajo: arrastra ENV, LFO, MACRO o una fuente de la barra MODULACIÓN sobre cualquier perilla. Clic derecho en la perilla para ajustar o quitar."),
          { 430, 12, 944, 26 });
    for (auto* r : rows) r->repaint();
}

void MatrixPage::resized()
{
    for (int i = 0; i < rows.size(); ++i)
        rows[i]->setBounds (22 + (i / 8) * 686, 56 + (i % 8) * 70, 672, 62);
}

//==============================================================================
SettingsPage::SettingsPage (ReggaeluxProcessor& p) : proc (p), route (p, "f_route")
{
    const std::pair<const char*, const char*> defs[] = { { "volume", "VOLUMEN" }, { "velsens", "SENS. VELOCIDAD" }, { "bend", "PITCH BEND" },
                                                         { "voices", "VOCES" }, { "glide", "GLIDE" } };
    for (auto& d : defs)
    {
        knobs.push_back (std::make_unique<RKnob> (p, d.first, U (d.second), col::light, 0, true));
        addAndMakeVisible (*knobs.back());
    }
    legatoAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "legato", legato);
    addAndMakeVisible (legato);
    addAndMakeVisible (route);
    openFolder.onClick = []
    {
        auto dir = ReggaeluxProcessor::userPresetFolder();
        dir.createDirectory();
        dir.revealToUser();
    };
    addAndMakeVisible (openFolder);
}

void SettingsPage::paint (juce::Graphics& g)
{
    drawPanel (g, { 8, 0, 680, 300 });
    drawPanel (g, { 704, 0, 688, 300 });
    drawPanel (g, { 8, 312, 1384, 328 });
    sectionTitle (g, U ("INTERPRETACIÓN"), { 26, 12, 400, 26 });
    sectionTitle (g, "PRESETS Y ARCHIVOS", { 722, 12, 400, 26 });
    sectionTitle (g, "TRUCOS", { 26, 324, 400, 26 });

    g.setFont (font (11.5f));
    g.setColour (col::light.withAlpha (0.8f));
    g.drawText ("RUTEO DE FILTROS", juce::Rectangle<int> (330, 214, 160, 30), juce::Justification::centredLeft, false);

    g.setFont (font (12.0f, false));
    g.setColour (col::light.withAlpha (0.8f));
    g.drawFittedText (U ("Tus presets se guardan con el botón GUARDAR de arriba, en:\n")
                          + ReggaeluxProcessor::userPresetFolder().getFullPathName()
                          + U ("\n\nLas wavetables importadas y las muestras se recuerdan por su ruta: si mueves el archivo, el preset no lo encontrará."),
                      { 722, 50, 650, 120 }, juce::Justification::topLeft, 7);

    const juce::String tips = U (
        "•  Arrastra las pestañas ENV / LFO, las fuentes de la barra MODULACIÓN (NOTA, VELOCIDAD, ALEATORIO, PRESIÓN, MOD WHEEL) o el nombre de un MACRO sobre cualquier perilla para modularla.\n"
        "•  El anillo lima alrededor de la perilla muestra cuánto la mueve cada modulación; el punto blanco es su valor en vivo. La barra MODULACIÓN dice cuántos destinos tiene cada fuente.\n"
        "•  Clic derecho en una perilla modulada: cambia la cantidad o quita la modulación. Doble clic: vuelve al valor por defecto.\n"
        "•  En la página MATRIZ ves y editas las 16 modulaciones con su cantidad exacta.\n"
        "•  OSC → IMPORTAR WAV… carga tus propias wavetables (archivos con ciclos de 2048 muestras, o cualquier sonido corto). EDITAR TABLA abre el editor.\n"
        "•  La franja ARP (abajo en SINTE) arpegia lo que tocas: modo, velocidad, ritmo (TRESILLO, DEMBOW, CONTRATIEMPO), octavas, gate y swing. Sigue el tempo de Ableton.\n"
        "•  LFO en modo LIBRE con SYNC queda amarrado al compás de Ableton: perfecto para wobbles en 1/8 o 1/16.\n"
        "•  VOCES = 1 lo vuelve monofónico (bajos y leads con glide). LEGATO evita re-disparar las envolventes al ligar notas.");
    g.setFont (font (12.0f, false));
    g.setColour (col::light.withAlpha (0.8f));
    g.drawFittedText (tips, { 26, 360, 1340, 230 }, juce::Justification::topLeft, 20);

    g.setFont (font (10.5f, false));
    g.setColour (col::dim);
    g.drawText (U ("REGGAELUX 1.0 · PERREO LABS"), juce::Rectangle<int> (1100, 604, 280, 24), juce::Justification::centredRight, false);
}

void SettingsPage::resized()
{
    rowOfKnobs (knobs, { 20, 50, 656, 140 }, 120);
    legato.setBounds (30, 214, 290, 30);
    route.setBounds (490, 214, 170, 28);
    openFolder.setBounds (722, 200, 260, 36);
}
} // namespace ui
