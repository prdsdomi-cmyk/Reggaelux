#include "Look.h"

namespace ui
{
// Cuando la ventana se achica, el texto pequeño crece un poco para seguir legible (lo fija el editor).
static std::atomic<float> textBoost { 1.0f };
void setTextBoost (float b) { textBoost = juce::jlimit (1.0f, 1.3f, b); }

static float boosted (float size)
{
    // solo el texto pequeño (≤ 12 pt): los títulos grandes ya se leen bien a cualquier tamaño
    const float b = textBoost.load();
    return size <= 12.0f ? size * (1.0f + (b - 1.0f) * juce::jlimit (0.0f, 1.0f, (13.0f - size) / 4.0f)) : size;
}

// Tipografías de interfaz de cada sistema: vectoriales, con buen hinting, y con métricas parecidas en Mac y Windows.
static juce::String sansName()
{
   #if JUCE_MAC
    return "Helvetica Neue";
   #elif JUCE_WINDOWS
    return "Segoe UI";
   #else
    return juce::Font::getDefaultSansSerifFontName();
   #endif
}

static juce::String monoName()
{
   #if JUCE_MAC
    return "Menlo";
   #elif JUCE_WINDOWS
    return "Consolas";
   #else
    return juce::Font::getDefaultMonospacedFontName();
   #endif
}

juce::Font font (float size, bool bold, bool italic)
{
    int style = juce::Font::plain;
    if (bold) style |= juce::Font::bold;
    if (italic) style |= juce::Font::italic;
    return juce::Font (juce::FontOptions (sansName(), boosted (size), style));
}

juce::Font monoFont (float size)
{
    // la mono pequeña se dibuja un punto más grande y en negrita ligera: a 9 pt se deshacía al reducir
    return juce::Font (juce::FontOptions (monoName(), boosted (size + 0.5f), juce::Font::plain));
}

void glowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Colour c, juce::Justification j, float)
{
    g.setColour (c);
    g.drawText (t, r, j, false);
}

void drawSpaced (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float tracking, juce::Justification j)
{
    juce::GlyphArrangement ga;
    const auto f = g.getCurrentFont();
    float x = 0.0f;
    for (auto ch : t)
    {
        const juce::String s = juce::String::charToString (ch);
        ga.addLineOfText (f, s, x, 0.0f);
        x += juce::GlyphArrangement::getStringWidth (f, s) + tracking;
    }
    x -= tracking;
    float ox = r.getX();
    if (j.testFlags (juce::Justification::horizontallyCentred)) ox = r.getCentreX() - x * 0.5f;
    else if (j.testFlags (juce::Justification::right)) ox = r.getRight() - x;
    const float baseline = r.getCentreY() + (f.getAscent() - f.getDescent()) * 0.5f;
    ga.moveRangeOfGlyphs (0, -1, ox, baseline);
    ga.draw (g);
}

void sectionTitle (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r)
{
    g.setFont (font (12.0f, true));
    g.setColour (col::light);
    drawSpaced (g, t, r.toFloat(), 2.2f, juce::Justification::centredLeft);
}

void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour rim)
{
    auto rf = r.toFloat().reduced (0.5f);
    g.setColour (col::dark);
    g.fillRoundedRectangle (rf, 6.0f);
    g.setColour (rim == col::light ? col::gray : rim);
    g.drawRoundedRectangle (rf, 6.0f, 1.0f);
}

void drawScreen (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (col::black);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (col::light.withAlpha (0.035f));
    for (int i = 1; i < 10; ++i) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (float) i / 10.0f), r.getY() + 2, r.getBottom() - 2);
    for (int i = 1; i < 5; ++i)  g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 5.0f), r.getX() + 2, r.getRight() - 2);
    g.setColour (col::gray);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
}

KnobGeom knobGeom (juce::Rectangle<float> b, bool big)
{
    b = b.reduced (big ? 8.0f : 3.0f);
    KnobGeom k;
    k.centre = b.getCentre();
    k.radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    k.thick = big ? 4.0f : juce::jlimit (2.0f, 3.0f, k.radius * 0.13f);
    k.arcR = k.radius - k.thick * 0.5f;
    return k;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, col::raised);
    setColour (juce::ComboBox::textColourId, col::light);
    setColour (juce::ComboBox::outlineColourId, col::gray);
    setColour (juce::ComboBox::arrowColourId, col::dim);
    setColour (juce::PopupMenu::backgroundColourId, col::dark);
    setColour (juce::PopupMenu::textColourId, col::light);
    setColour (juce::PopupMenu::headerTextColourId, col::lime);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::lime);
    setColour (juce::PopupMenu::highlightedTextColourId, col::black);
    setColour (juce::BubbleComponent::backgroundColourId, col::dark);
    setColour (juce::BubbleComponent::outlineColourId, col::gray);
    setColour (juce::TooltipWindow::backgroundColourId, col::dark);
    setColour (juce::TooltipWindow::outlineColourId, col::gray);
    setColour (juce::TooltipWindow::textColourId, col::light);
    setColour (juce::TextButton::buttonOnColourId, col::lime);
    setColour (juce::Label::textColourId, col::light);
    setColour (juce::ScrollBar::thumbColourId, col::gray);
    setColour (juce::AlertWindow::backgroundColourId, col::dark);
    setColour (juce::AlertWindow::textColourId, col::light);
    setColour (juce::AlertWindow::outlineColourId, col::gray);
    setColour (juce::TextEditor::backgroundColourId, col::black);
    setColour (juce::TextEditor::outlineColourId, col::gray);
    setColour (juce::TextEditor::focusedOutlineColourId, col::lime);
    setColour (juce::TextEditor::textColourId, col::light);
    setColour (juce::TextEditor::highlightColourId, col::lime.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, col::lime);
}

void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto c = s.findColour (juce::Slider::rotarySliderFillColourId);
    const bool big = (bool) s.getProperties()["big"];
    const bool bipolar = (bool) s.getProperties()["bipolar"];
    const auto k = knobGeom (juce::Rectangle<int> (x, y, w, h).toFloat(), big);
    const float angle = a0 + pos * (a1 - a0);
    const auto centre = k.centre;

    // pista
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, k.arcR, k.arcR, 0, a0, a1, true);
    g.setColour (col::gray);
    g.strokePath (track, juce::PathStrokeType (k.thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // valor
    const float from = bipolar ? (a0 + a1) * 0.5f : a0;
    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, k.arcR, k.arcR, 0, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (s.isEnabled() ? c : col::dim);
        g.strokePath (value, juce::PathStrokeType (k.thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // cuerpo
    const float bodyR = k.arcR - k.thick * 0.5f - (big ? 5.0f : 3.0f);
    auto body = juce::Rectangle<float> (bodyR * 2, bodyR * 2).withCentre (centre);
    g.setColour (col::raised);
    g.fillEllipse (body);
    g.setColour (col::gray);
    g.drawEllipse (body, 1.0f);

    // aguja
    const juce::Point<float> tip (centre.x + std::sin (angle) * bodyR * 0.82f, centre.y - std::cos (angle) * bodyR * 0.82f);
    const juce::Point<float> start (centre.x + std::sin (angle) * bodyR * 0.25f, centre.y - std::cos (angle) * bodyR * 0.25f);
    g.setColour (col::light);
    g.drawLine ({ start, tip }, big ? 2.6f : 1.8f);
}

void LnF::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                            juce::Slider::SliderStyle style, juce::Slider& s)
{
    auto r = juce::Rectangle<int> (x, y, w, h).toFloat();
    if (style == juce::Slider::LinearVertical)
    {
        // rueda (pitch / mod)
        auto slot = r.withSizeKeepingCentre (juce::jmin (22.0f, r.getWidth()), r.getHeight());
        g.setColour (col::raised);
        g.fillRoundedRectangle (slot, 5.0f);
        g.setColour (col::gray);
        g.drawRoundedRectangle (slot.reduced (0.5f), 5.0f, 1.0f);
        const float ty = juce::jlimit (slot.getY() + 5.0f, slot.getBottom() - 5.0f, pos);
        auto thumb = juce::Rectangle<float> (slot.getWidth() - 6.0f, 4.0f).withCentre ({ slot.getCentreX(), ty });
        g.setColour (col::lime);
        g.fillRoundedRectangle (thumb, 2.0f);
        return;
    }

    // barra horizontal bipolar (matriz)
    auto bar = r.reduced (0.0f, r.getHeight() * 0.36f);
    g.setColour (col::black);
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (col::gray);
    g.drawRoundedRectangle (bar.reduced (0.5f), 3.0f, 1.0f);
    const float mid = bar.getCentreX();
    const float px = juce::jlimit (bar.getX(), bar.getRight(), pos);
    const auto c = s.findColour (juce::Slider::trackColourId);
    auto fillR = juce::Rectangle<float> (juce::jmin (mid, px), bar.getY() + 2.0f, std::abs (px - mid), bar.getHeight() - 4.0f);
    g.setColour (c);
    g.fillRoundedRectangle (fillR, 2.0f);
    g.setColour (col::dim);
    g.drawVerticalLine ((int) mid, bar.getY() - 3.0f, bar.getBottom() + 3.0f);
}

void LnF::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const bool on = b.getToggleState();
    auto r = b.getLocalBounds().toFloat();
    if ((bool) b.getProperties()["power"])
    {
        const float d = juce::jmin (14.0f, juce::jmin (r.getWidth(), r.getHeight()) - 4.0f);
        auto c = juce::Rectangle<float> (d, d).withCentre (r.getCentre());
        g.setColour (on ? col::lime : (over ? col::light : col::dim));
        g.drawEllipse (c, 2.0f);
        if (on) g.fillEllipse (c.reduced (4.0f));
        return;
    }

    // casilla con texto
    auto box = r.removeFromLeft (r.getHeight()).reduced (5.0f);
    g.setColour (col::black);
    g.fillRoundedRectangle (box, 3.0f);
    g.setColour (on ? col::lime : (over ? col::light : col::gray));
    g.drawRoundedRectangle (box, 3.0f, 1.0f);
    if (on)
    {
        g.setColour (col::lime);
        g.fillRoundedRectangle (box.reduced (3.0f), 1.5f);
    }
    g.setColour (on ? col::light : col::light.withAlpha (0.75f));
    g.setFont (font (11.5f));
    g.drawText (b.getButtonText(), r.toNearestInt().withTrimmedLeft (2), juce::Justification::centredLeft, false);
}

void LnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto c = b.findColour (juce::TextButton::buttonOnColourId);
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const bool tab = (bool) b.getProperties()["tab"];
    if (tab && ! on)
    {
        if (over || down)
        {
            g.setColour (col::raised);
            g.fillRoundedRectangle (r, 4.0f);
        }
        return;
    }
    if (on)
    {
        g.setColour (tab ? col::raised.brighter (0.08f) : c.withAlpha (0.12f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (tab ? col::gray.brighter (0.2f) : c);
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        return;
    }
    g.setColour (over || down ? col::raised.brighter (0.06f) : col::raised);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (over ? col::dim : col::gray);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
}

void LnF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    const auto name = b.getName();
    if (name == "prev" || name == "next")
    {
        auto r = b.getLocalBounds().toFloat();
        const float cx = r.getCentreX(), cy = r.getCentreY(), s = name == "prev" ? -4.0f : 4.0f;
        juce::Path t;
        t.addTriangle (cx - s, cy - 5.0f, cx - s, cy + 5.0f, cx + s, cy);
        g.setColour (over ? col::lime : col::light);
        g.fillPath (t);
        return;
    }
    const bool on = b.getToggleState();
    const bool tab = (bool) b.getProperties()["tab"];
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (on ? b.findColour (juce::TextButton::buttonOnColourId)
                    : (over ? col::light : col::light.withAlpha (tab ? 0.55f : 0.8f)));
    auto r = b.getLocalBounds().reduced (4, 0).toFloat();
    if (tab) drawSpaced (g, b.getButtonText(), r, 1.6f, juce::Justification::centred);
    else g.drawFittedText (b.getButtonText(), r.toNearestInt(), juce::Justification::centred, 1);
}

juce::Font LnF::getTextButtonFont (juce::TextButton& b, int h)
{
    if ((bool) b.getProperties()["tab"]) return font (juce::jmin (13.0f, (float) h * 0.4f));
    return font (juce::jmin (11.5f, (float) h * 0.44f));
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.isMouseOver (true) ? col::dim : box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 3.5f, ay - 1.8f);
    arrow.lineTo (ax, ay + 1.8f);
    arrow.lineTo (ax + 3.5f, ay - 1.8f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.strokePath (arrow, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LnF::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

juce::Font LnF::getComboBoxFont (juce::ComboBox& b) { return font (juce::jmin (12.0f, (float) b.getHeight() * 0.5f)); }
juce::Font LnF::getPopupMenuFont() { return font (13.0f, true); }

void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (col::gray);
    g.drawRect (0, 0, w, h, 1);
}

void LnF::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (col::dark);
    g.fillRoundedRectangle (body, 4.0f);
    g.setColour (col::lime);
    g.drawRoundedRectangle (body.reduced (0.5f), 4.0f, 1.0f);
}
} // namespace ui
