#include "Widgets.h"

namespace ui
{
//==============================================================================
juce::String formatValue (const juce::String& id, float v)
{
    auto pct = [] (float x) { return juce::String (juce::roundToInt (x * 100.0f)) + "%"; };
    auto secs = [] (float s) { return s < 1.0f ? juce::String (juce::roundToInt (s * 1000.0f)) + " ms" : juce::String (s, s < 10.0f ? 2 : 1) + " s"; };
    if (id.endsWith ("_cut"))
        return v >= 1000.0f ? juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    if (id.endsWith ("_pan"))
    {
        const int p = juce::roundToInt (v * 100.0f);
        return p == 0 ? juce::String ("C") : (p < 0 ? "L" + juce::String (-p) : "R" + juce::String (p));
    }
    if (id.endsWith ("_semi") || id.endsWith ("_tune")) return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " st";
    if (id.endsWith ("_fine")) return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " ct";
    if (id.endsWith ("_uni") || id == "voices") return juce::String (juce::roundToInt (v));
    if (id == "bend") return juce::String (juce::roundToInt (v)) + " st";
    if (id == "arp_oct") return juce::String (juce::roundToInt (v));
    if (id == "glide" || id.endsWith ("_delay")) return v < 0.0005f ? juce::String ("OFF") : secs (v);
    if (id.length() == 4 && id[0] == 'e' && id[2] == '_') // e1_a, e2_d...
        return id.endsWithChar ('s') ? pct (v) : secs (v);
    if (id.startsWith ("l") && id.endsWith ("_rate")) return juce::String (v, v < 10.0f ? 2 : 1) + " Hz";
    if (id == "volume" || id == "comp_thr" || id == "comp_gain" || id == "exp_thr" || id.startsWith ("eq_"))
        return (v > 0.05f && ! id.endsWith ("_thr") ? "+" : "") + juce::String (v, 1) + " dB";
    if (id.endsWith ("_ratio")) return juce::String (v, 1) + ":1";
    return juce::String();
}

RKnob::RKnob (ReggaeluxProcessor& p, const juce::String& id, const juce::String& text, juce::Colour c, int src, bool isBig)
    : proc (p), source (src), big (isBig), colour (c)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    slider.getProperties().set ("big", big);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.addMouseListener (this, false);
    slider.onValueChange = [this] { updateValue(); };
    addAndMakeVisible (slider);

    label.setJustificationType (juce::Justification::centred);
    applyFonts = [this, isBig = big] { label.setFont (font (isBig ? 11.5f : 10.0f)); value.setFont (monoFont (isBig ? 11.0f : 9.5f)); };
    applyFonts();
    label.setColour (juce::Label::textColourId, source > 0 ? col::lime : col::light.withAlpha (0.82f));
    label.setInterceptsMouseClicks (false, false);
    label.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (label);

    value.setJustificationType (juce::Justification::centred);
    value.setColour (juce::Label::textColourId, c == col::lime ? col::lime : col::dim);
    value.setInterceptsMouseClicks (false, false);
    value.setMinimumHorizontalScale (0.7f);
    addAndMakeVisible (value);

    setParam (id, text);
    startTimerHz (24);
}

void RKnob::updateValue()
{
    juce::String t;
    if (auto* prm = proc.apvts.getParameter (paramId))
    {
        const float v = prm->convertFrom0to1 (prm->getValue());
        t = formatValue (paramId, v);
        if (t.isEmpty())
        {
            const auto r = prm->getNormalisableRange();
            if (r.start >= 0.0f && r.end <= 1.0f) t = juce::String (juce::roundToInt (v * 100.0f)) + "%";
            else if (r.start < 0.0f && r.end <= 1.0f) t = (v > 0.005f ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%";
            else t = juce::String (v, std::abs (v) < 10.0f ? 2 : 1);
        }
    }
    value.setText (t, juce::dontSendNotification);
}

void RKnob::setParam (const juce::String& id, const juce::String& text)
{
    att.reset();
    paramId = id;
    label.setText (text, juce::dontSendNotification);
    dest = rx::destIndexForParam (id);
    if (auto* prm = proc.apvts.getParameter (id))
    {
        const auto r = prm->getNormalisableRange();
        slider.getProperties().set ("bipolar", r.start < 0.0f && r.end > 0.0f && id != "volume" && id != "comp_thr" && id != "exp_thr");
        att = std::make_unique<APVTS::SliderAttachment> (proc.apvts, id, slider);
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    }
    updateValue();
    lastHash = -999.0f;
    repaint();
}

void RKnob::lookAndFeelChanged() { if (applyFonts) applyFonts(); }

void RKnob::resized()
{
    auto r = getLocalBounds();
    if (compact)
    {
        slider.setBounds (r.removeFromLeft (juce::jmin (r.getHeight(), 40)));
        r.removeFromLeft (2);
        label.setJustificationType (juce::Justification::bottomLeft);
        value.setJustificationType (juce::Justification::topLeft);
        label.setBounds (r.removeFromTop (r.getHeight() / 2));
        value.setBounds (r);
        return;
    }
    label.setJustificationType (juce::Justification::centred);
    value.setJustificationType (juce::Justification::centred);
    value.setBounds (r.removeFromBottom (big ? 14 : 12));
    label.setBounds (r.removeFromBottom (big ? 15 : 13));
    slider.setBounds (r);
}

void RKnob::paintOverChildren (juce::Graphics& g)
{
    const auto k = knobGeom (slider.getBounds().toFloat(), big);
    const auto rp = slider.getRotaryParameters();
    const float a0 = rp.startAngleRadians, a1 = rp.endAngleRadians;

    if (dragOver)
    {
        g.setColour (col::pink.withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (k.radius * 2 + 8, k.radius * 2 + 8).withCentre (k.centre));
        g.setColour (col::pink);
        g.drawEllipse (juce::Rectangle<float> (k.radius * 2 + 8, k.radius * 2 + 8).withCentre (k.centre), 1.5f);
    }
    if (dest < 0) return;

    const auto mods = proc.modsForDest (dest);
    if (mods.empty()) return;
    const float base = proc.paramNorm (paramId);
    float ringR = k.arcR + k.thick * 0.5f + 2.2f;
    for (auto& m : mods)
    {
        const float to = juce::jlimit (0.0f, 1.0f, base + m.amt);
        juce::Path arc;
        arc.addCentredArc (k.centre.x, k.centre.y, ringR, ringR, 0, a0 + juce::jmin (base, to) * (a1 - a0), a0 + juce::jmax (base, to) * (a1 - a0), true);
        g.setColour (col::lime);
        g.strokePath (arc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        ringR += 3.0f;
    }

    const float disp = proc.modDisplay[(size_t) dest].load();
    if (disp >= 0.0f)
    {
        const float ang = a0 + disp * (a1 - a0) - juce::MathConstants<float>::halfPi;
        const juce::Point<float> pt (k.centre.x + std::cos (ang) * k.arcR, k.centre.y + std::sin (ang) * k.arcR);
        g.setColour (col::pink.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (k.thick * 3.2f, k.thick * 3.2f).withCentre (pt));
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (k.thick * 1.4f, k.thick * 1.4f).withCentre (pt));
    }
}

void RKnob::timerCallback()
{
    if (dest < 0) return;
    const float disp = proc.modDisplay[(size_t) dest].load();
    float hash = proc.paramNorm (paramId);
    for (auto& m : proc.modsForDest (dest)) hash += m.amt * (float) (m.slot + 3) + (float) m.src * 0.001f;
    if (std::abs (disp - lastDisp) > 0.002f || std::abs (hash - lastHash) > 1.0e-5f)
    {
        lastDisp = disp;
        lastHash = hash;
        repaint();
    }
}

void RKnob::mouseDown (const juce::MouseEvent& e)
{
    dragging = false;
    if (e.mods.isPopupMenu() && dest >= 0) showModMenu();
}

void RKnob::mouseDrag (const juce::MouseEvent& e)
{
    if (source <= 0 || dragging || e.eventComponent != this || e.getDistanceFromDragStart() < 5) return;
    if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        dragging = true;
        c->startDragging ("src:" + juce::String (source), &label);
    }
}

bool RKnob::isInterestedInDragSource (const SourceDetails& d)
{
    return dest >= 0 && d.description.toString().startsWith ("src:");
}

void RKnob::itemDropped (const SourceDetails& d)
{
    dragOver = false;
    const int src = d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue();
    proc.addModulation (src, dest);
    repaint();
}

void RKnob::showModMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader (label.getText() + " · MODULACIONES");
    const auto mods = proc.modsForDest (dest);
    const auto names = rx::sourceNames();
    static const int amounts[] = { -100, -50, -25, -10, 10, 25, 50, 100 };
    if (mods.empty())
        m.addItem (1, rx::U ("Arrastra un ENV, LFO, MACRO o fuente aquí"), false);
    for (auto& md : mods)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < 8; ++i)
            sub.addItem (10000 + md.slot * 100 + i, (amounts[i] > 0 ? "+" : "") + juce::String (amounts[i]) + "%");
        sub.addSeparator();
        sub.addItem (10000 + md.slot * 100 + 99, "QUITAR");
        m.addSubMenu (names[md.src] + "   " + (md.amt >= 0 ? "+" : "") + juce::String (juce::roundToInt (md.amt * 100)) + "%", sub);
    }
    juce::Component::SafePointer<RKnob> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
    {
        if (safe == nullptr || r < 10000) return;
        const int slot = (r - 10000) / 100, k = (r - 10000) % 100;
        if (k == 99) safe->proc.removeModulation (slot);
        else if (k < 8) safe->proc.setParam (rx::slotId (slot, "amt"), (float) amounts[k] / 100.0f);
    });
}

//==============================================================================
void SourceButton::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging && e.getDistanceFromDragStart() > 5)
        if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
        {
            dragging = true;
            c->startDragging ("src:" + juce::String (source), this);
        }
    juce::TextButton::mouseDrag (e);
}

void SourceButton::mouseUp (const juce::MouseEvent& e)
{
    dragging = false;
    juce::TextButton::mouseUp (e);
}

//==============================================================================
ChoiceBox::ChoiceBox (ReggaeluxProcessor& p, const juce::String& id) : proc (p)
{
    onChange = [this]
    {
        if (updating || att == nullptr) return;
        const int id2 = getSelectedId();
        if (id2 >= 1000)
        {
            att->sendInitialUpdate();
            if (onExtra) onExtra (id2);
        }
        else if (id2 > 0) att->setValueAsCompleteGesture ((float) (id2 - 1));
    };
    setParam (id);
}

void ChoiceBox::setParam (const juce::String& id)
{
    att.reset();
    updating = true;
    clear (juce::dontSendNotification);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
    {
        if (id.endsWith ("_wt"))
        {
            // tablas de fábrica primero; PERSONALIZADO al final
            for (int i = 0; i < c->choices.size(); ++i)
                if (i != rx::customTableIndex) addItem (c->choices[i], i + 1);
            addSeparator();
            addItem (c->choices[rx::customTableIndex], rx::customTableIndex + 1);
        }
        else if (id == "smp_type")
        {
            for (int i = 0; i < rx::firstFactorySampleChoice; ++i) addItem (c->choices[i], i + 1);
            juce::String cat;
            for (int i = 0; i < rx::numFactorySamples; ++i)
            {
                const auto ci = rx::U (rx::sampleInfo()[i].category);
                if (ci != cat) { addSectionHeading (ci); cat = ci; }
                addItem (c->choices[rx::firstFactorySampleChoice + i], rx::firstFactorySampleChoice + i + 1);
            }
        }
        else
            addItemList (c->choices, 1);
        att = std::make_unique<juce::ParameterAttachment> (*c, [this] (float v)
        {
            updating = true;
            setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification);
            updating = false;
        });
        att->sendInitialUpdate();
    }
    updating = false;
}

//==============================================================================
void drawWavetable3D (juce::Graphics& g, juce::Rectangle<float> r, const rx::Wavetable& wt, float pos, float alpha, int maxRows)
{
    const auto* t = &wt;
    const int nf = t->numFrames;
    const int rows = juce::jmin (nf, maxRows), cols = 72;
    auto project = [&r] (float c01, float depth, float v)
    {
        return juce::Point<float> (r.getX() + r.getWidth() * (0.03f + 0.70f * c01 + 0.25f * depth),
                                   r.getY() + r.getHeight() * (0.78f - 0.48f * depth) - v * r.getHeight() * 0.17f);
    };
    auto sampleAt = [t] (int frame, float c01)
    {
        const float* tb = t->table (frame, 2);
        return tb[juce::jlimit (0, rx::Wavetable::size - 1, (int) (c01 * (rx::Wavetable::size - 1)))];
    };

    for (int ri = rows - 1; ri >= 0; --ri)
    {
        const float depth = rows > 1 ? (float) ri / (float) (rows - 1) : 0.0f;
        const int frame = juce::roundToInt (depth * (float) (nf - 1));
        juce::Path p;
        for (int c = 0; c < cols; ++c)
        {
            const float c01 = (float) c / (float) (cols - 1);
            const auto pt = project (c01, depth, sampleAt (frame, c01));
            if (c == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (col::light.withAlpha ((0.10f + 0.32f * (1.0f - depth)) * alpha));
        g.strokePath (p, juce::PathStrokeType (1.0f));
    }
    for (int c = 0; c < cols; c += 6)
    {
        const float c01 = (float) c / (float) (cols - 1);
        juce::Path p;
        for (int ri = 0; ri < rows; ++ri)
        {
            const float depth = rows > 1 ? (float) ri / (float) (rows - 1) : 0.0f;
            const auto pt = project (c01, depth, sampleAt (juce::roundToInt (depth * (float) (nf - 1)), c01));
            if (ri == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (col::light.withAlpha (0.10f * alpha));
        g.strokePath (p, juce::PathStrokeType (0.8f));
    }

    pos = juce::jlimit (0.0f, 1.0f, pos);
    const float fpos = pos * (float) (nf - 1);
    const int fa = (int) fpos, fb = juce::jmin (fa + 1, nf - 1);
    const float pf = fpos - (float) fa;
    juce::Path cur;
    for (int c = 0; c < 128; ++c)
    {
        const float c01 = (float) c / 127.0f;
        const float v = sampleAt (fa, c01) * (1.0f - pf) + sampleAt (fb, c01) * pf;
        const auto pt = project (c01, pos, v);
        if (c == 0) cur.startNewSubPath (pt); else cur.lineTo (pt);
    }
    g.setColour (col::lime.withAlpha (alpha));
    g.strokePath (cur, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
}

WavetableView::WavetableView (ReggaeluxProcessor& p, int o) : proc (p), osc (o)
{
    setTooltip (rx::U ("Doble clic para abrir el editor de wavetable"));
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (30);
    timerCallback();
}

void WavetableView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (auto* host = findParentComponentOfClass<WtEditHost>()) host->openWavetableEditor (osc);
}

void WavetableView::timerCallback()
{
    const auto* t = proc.tableForOsc (osc);
    const int ver = proc.tableVersion (osc);
    const int d = rx::oscDest (osc, rx::kPos);
    float pos = proc.modDisplay[(size_t) d].load();
    if (pos < 0.0f) pos = proc.paramNorm ("o" + juce::String (osc + 1) + "_pos");
    const bool on = proc.paramNorm ("o" + juce::String (osc + 1) + "_on") > 0.5f;
    if (t != cached || ver != lastVer || std::abs (pos - lastPos) > 0.001f || on != lastOn)
    {
        cached = t;
        lastVer = ver;
        lastPos = pos;
        lastOn = on;
        repaint();
    }
}

void WavetableView::paint (juce::Graphics& g)
{
    // siempre pedimos la tabla actual (la anterior pudo liberarse)
    if (const auto* t = proc.tableForOsc (osc))
        drawWavetable3D (g, getLocalBounds().toFloat(), *t, lastPos, lastOn ? 1.0f : 0.35f, 22);
}

//==============================================================================
FilterView::FilterView (ReggaeluxProcessor& p, int f) : proc (p), filter (f)
{
    for (auto& k : key) k = -99.0f;
    startTimerHz (20);
    timerCallback();
}

void FilterView::timerCallback()
{
    const auto p = "f" + juce::String (filter + 1) + "_";
    auto real = [this] (const juce::String& id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const int type = (int) real (p + "type");
    float cut = real (p + "cut");
    const int cd = rx::filtDest (filter, rx::kCut);
    const float disp = proc.modDisplay[(size_t) cd].load();
    if (disp >= 0.0f) cut = proc.apvts.getParameter (p + "cut")->convertFrom0to1 (disp);
    const float res = real (p + "res"), drv = real (p + "drv"), mix = real (p + "mix");
    const bool isOn = real (p + "on") > 0.5f;
    const float nk[7] = { (float) type, cut, res, drv, mix, isOn ? 1.0f : 0.0f, 0 };
    bool changed = false;
    for (int i = 0; i < 6; ++i)
        if (std::abs (nk[i] - key[i]) > (i == 1 ? 0.5f : 1.0e-4f)) changed = true;
    if (changed)
    {
        std::copy (nk, nk + 7, key);
        on = isOn;
        recompute (type, cut, res, drv, mix);
        repaint();
    }
}

void FilterView::recompute (int type, float cut, float res, float drv, float mix)
{
    constexpr int N = 4096;
    constexpr float sr = 48000.0f, amp = 1.0e-3f;
    rx::FilterChannel fc;
    fc.prepare();
    const float gc = rx::cutoffToG (cut, sr);
    std::vector<std::complex<float>> buf ((size_t) N);
    for (int i = 0; i < N; ++i)
        buf[(size_t) i] = { fc.process (i == 0 ? amp : 0.0f, type, gc, res, sr / cut, drv, mix) / amp, 0.0f };
    rx::fft (buf, false);

    response.assign (160, 0.0f);
    for (int i = 0; i < 160; ++i)
    {
        const float f = 20.0f * std::pow (1000.0f, (float) i / 159.0f);
        const float bin = f / sr * (float) N;
        const int b0 = juce::jlimit (0, N / 2 - 1, (int) bin);
        const float fr = bin - (float) b0;
        const float m = std::abs (buf[(size_t) b0]) * (1.0f - fr) + std::abs (buf[(size_t) (b0 + 1)]) * fr;
        response[(size_t) i] = juce::Decibels::gainToDecibels (m, -60.0f);
    }
}

void FilterView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto axis = r.removeFromLeft (30.0f);
    drawScreen (g, r);
    g.setFont (monoFont (9.0f));
    g.setColour (col::dim);
    const char* lbl[] = { "+12", "0", "-12", "-24", "-36" };
    for (int i = 0; i < 5; ++i)
    {
        const float y = r.getY() + r.getHeight() * (0.06f + 0.88f * (float) i / 4.0f);
        g.drawText (lbl[i], juce::Rectangle<float> (axis.getX(), y - 6, axis.getWidth() - 4, 12).toNearestInt(), juce::Justification::centredRight, false);
    }
    if (response.empty()) return;

    auto yFor = [&r] (float db)
    {
        const float t = (12.0f - juce::jlimit (-36.0f, 12.0f, db)) / 48.0f;
        return r.getY() + r.getHeight() * (0.06f + 0.88f * t);
    };
    juce::Path line, fill;
    for (int i = 0; i < (int) response.size(); ++i)
    {
        const float x = r.getX() + 2.0f + (r.getWidth() - 4.0f) * (float) i / (float) (response.size() - 1);
        const float y = on ? yFor (response[(size_t) i]) : yFor (0.0f);
        if (i == 0) { line.startNewSubPath (x, y); fill.startNewSubPath (x, r.getBottom() - 1); fill.lineTo (x, y); }
        else { line.lineTo (x, y); fill.lineTo (x, y); }
    }
    fill.lineTo (r.getRight() - 2.0f, r.getBottom() - 1.0f);
    fill.closeSubPath();
    const auto c = on ? col::lime : col::dim;
    g.setGradientFill (juce::ColourGradient (c.withAlpha (0.16f), 0, r.getY(), c.withAlpha (0.0f), 0, r.getBottom(), false));
    g.fillPath (fill);
    g.setColour (c);
    g.strokePath (line, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
}

//==============================================================================
void EnvView::timerCallback()
{
    const auto p = "e" + juce::String (env + 1) + "_";
    float nk[4];
    const char* s[] = { "a", "d", "s", "r" };
    for (int i = 0; i < 4; ++i) nk[i] = proc.apvts.getRawParameterValue (p + s[i])->load();
    bool changed = false;
    for (int i = 0; i < 4; ++i) if (nk[i] != key[i]) changed = true;
    if (changed) { std::copy (nk, nk + 4, key); repaint(); }
}

void EnvView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto axis = r.removeFromLeft (30.0f);
    drawScreen (g, r);
    g.setFont (monoFont (9.0f));
    g.setColour (col::dim);
    for (int i = 0; i <= 5; ++i)
    {
        const float y = r.getY() + 6.0f + (r.getHeight() - 12.0f) * (float) i / 5.0f;
        g.drawText (juce::String (juce::jmax (0.0, 1.0 - i * 0.2), 1), juce::Rectangle<float> (axis.getX(), y - 6, axis.getWidth() - 4, 12).toNearestInt(),
                    juce::Justification::centredRight, false);
    }

    const auto p = "e" + juce::String (env + 1) + "_";
    auto v = [this, &p] (const char* id) { return proc.apvts.getRawParameterValue (p + id)->load(); };
    const float wa = std::sqrt (v ("a")), wd = std::sqrt (v ("d")), wr = std::sqrt (v ("r")), sus = v ("s");
    const float hold = 0.3f * (wa + wd + wr) + 0.15f;
    const float total = wa + wd + hold + wr;
    auto plot = r.reduced (6.0f);
    auto X = [&] (float t) { return plot.getX() + plot.getWidth() * t / total; };
    auto Y = [&] (float val) { return plot.getBottom() - plot.getHeight() * val; };

    juce::Path line;
    line.startNewSubPath (X (0), Y (0));
    const int steps = 40;
    for (int i = 1; i <= steps; ++i) { const float u = (float) i / steps; line.lineTo (X (wa * u), Y (u)); }
    for (int i = 1; i <= steps; ++i) { const float u = (float) i / steps, q = 1.0f - u; line.lineTo (X (wa + wd * u), Y (sus + (1.0f - sus) * q * q * q)); }
    line.lineTo (X (wa + wd + hold), Y (sus));
    for (int i = 1; i <= steps; ++i) { const float u = (float) i / steps, q = 1.0f - u; line.lineTo (X (wa + wd + hold + wr * u), Y (sus * q * q * q)); }

    juce::Path fill (line);
    fill.lineTo (X (total), Y (0));
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (col::lime.withAlpha (0.16f), 0, plot.getY(), col::lime.withAlpha (0.0f), 0, plot.getBottom(), false));
    g.fillPath (fill);
    g.setColour (col::lime);
    g.strokePath (line, juce::PathStrokeType (2.0f));

    const juce::Point<float> pts[] = { { X (wa), Y (1) }, { X (wa + wd), Y (sus) }, { X (wa + wd + hold), Y (sus) }, { X (total), Y (0) } };
    for (auto& pt : pts)
    {
        g.setColour (col::black);
        g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre (pt));
        g.setColour (col::lime);
        g.drawEllipse (juce::Rectangle<float> (9, 9).withCentre (pt), 1.6f);
    }
}

//==============================================================================
void LfoView::timerCallback()
{
    const auto p = "l" + juce::String (lfo + 1) + "_";
    const int nk[3] = { (int) proc.apvts.getRawParameterValue (p + "shape")->load(), lfo, 0 };
    if (nk[0] != key[0] || nk[1] != key[1]) { key[0] = nk[0]; key[1] = nk[1]; repaint(); }
}

void LfoView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto axis = r.removeFromLeft (30.0f);
    drawScreen (g, r);
    g.setFont (monoFont (9.0f));
    g.setColour (col::dim);
    const char* lbl[] = { "1.0", "0.5", "0.0", "-0.5", "-1.0" };
    for (int i = 0; i < 5; ++i)
    {
        const float y = r.getY() + 8.0f + (r.getHeight() - 16.0f) * (float) i / 4.0f;
        g.drawText (lbl[i], juce::Rectangle<float> (axis.getX(), y - 6, axis.getWidth() - 4, 12).toNearestInt(), juce::Justification::centredRight, false);
    }
    const int shape = (int) proc.apvts.getRawParameterValue ("l" + juce::String (lfo + 1) + "_shape")->load();
    auto plot = r.reduced (6.0f, 8.0f);
    const float rnd[] = { 0.2f, 0.8f, -0.6f, 0.4f };
    juce::Path line;
    const int pts = 240;
    for (int i = 0; i <= pts; ++i)
    {
        const double t = 2.0 * i / pts;
        const int cyc = juce::jmin (1, (int) t);
        const double ph = t - cyc;
        const float val = rx::lfoShape (shape, ph, rnd[cyc + 1], rnd[cyc]);
        const float x = plot.getX() + plot.getWidth() * (float) i / pts;
        const float y = plot.getCentreY() - val * plot.getHeight() * 0.5f;
        if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
    }
    g.setColour (col::lime);
    g.strokePath (line, juce::PathStrokeType (2.0f));
}

//==============================================================================
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float lv[2] = { proc.meterL.load(), proc.meterR.load() };
    const char* names[2] = { "L", "R" };
    const int segs = 24;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto row = r.removeFromTop (r.getHeight() / (2 - ch)).reduced (0, 3);
        g.setColour (col::dim);
        g.setFont (font (10.0f));
        g.drawText (names[ch], row.removeFromLeft (14).toNearestInt(), juce::Justification::centred, false);
        const float db = juce::Decibels::gainToDecibels (lv[ch], -48.0f);
        const int lit = juce::roundToInt ((db + 48.0f) / 48.0f * segs);
        const float sw = row.getWidth() / segs;
        for (int s = 0; s < segs; ++s)
        {
            const float t = (float) s / (segs - 1);
            const auto c = t < 0.75f ? col::lime : (t < 0.92f ? col::light : juce::Colour (0xffff4d3d));
            g.setColour (s < lit ? c : col::gray);
            g.fillRect (row.getX() + s * sw + 0.5f, row.getY(), sw - 1.5f, row.getHeight());
        }
    }
}

void MiniScope::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScreen (g, r);
    constexpr int N = 400, mask = ReggaeluxProcessor::scopeSize - 1;
    const int end = proc.scopePos.load (std::memory_order_relaxed);
    int start = (end - 2 * N) & mask;
    for (int i = 0; i < N; ++i)
    {
        const float a = proc.scope[(size_t) ((start + i) & mask)], b = proc.scope[(size_t) ((start + i + 1) & mask)];
        if (a <= 0.0f && b > 0.0f) { start = (start + i) & mask; break; }
    }
    juce::Path p;
    for (int i = 0; i < N; ++i)
    {
        const float v = juce::jlimit (-1.0f, 1.0f, proc.scope[(size_t) ((start + i) & mask)]);
        const float x = r.getX() + 3.0f + (r.getWidth() - 6.0f) * (float) i / (N - 1);
        const float y = r.getCentreY() - v * r.getHeight() * 0.42f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (col::lime);
    g.strokePath (p, juce::PathStrokeType (1.4f));
}

//==============================================================================
Wheel::Wheel (ReggaeluxProcessor& p, bool isPitch) : proc (p), pitch (isPitch)
{
    slider.setSliderStyle (juce::Slider::LinearVertical);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange (pitch ? -1.0 : 0.0, 1.0, 0.0);
    slider.setValue (0.0, juce::dontSendNotification);
    slider.onValueChange = [this]
    {
        const double v = slider.getValue();
        auto m = pitch ? juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, 8192 + (int) (v * 8191.0)))
                       : juce::MidiMessage::controllerEvent (1, 1, juce::jlimit (0, 127, (int) (v * 127.0)));
        m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
        proc.midiCollector.addMessageToQueue (m);
    };
    if (pitch) slider.onDragEnd = [this] { slider.setValue (0.0); };
    addAndMakeVisible (slider);
}

void Wheel::resized() { slider.setBounds (getLocalBounds().withTrimmedBottom (16)); }

void Wheel::paint (juce::Graphics& g)
{
    g.setColour (col::dim);
    g.setFont (font (9.5f));
    g.drawText (pitch ? "PITCH" : "MOD", getLocalBounds().removeFromBottom (14), juce::Justification::centred, false);
}
} // namespace ui
