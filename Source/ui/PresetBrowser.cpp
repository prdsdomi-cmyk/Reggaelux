#include "PresetBrowser.h"
#include "../FactoryPresets.h"

namespace ui
{
namespace
{
const juce::String kAll = "TODOS", kFav = "FAVORITOS", kUser = "MIS PRESETS";

const juce::Rectangle<int> leftPanel   { 12, 6, 250, 628 };
const juce::Rectangle<int> centrePanel { 274, 6, 790, 628 };
const juce::Rectangle<int> rightPanel  { 1076, 6, 312, 628 };

juce::Path starPath (juce::Rectangle<float> r)
{
    juce::Path p;
    p.addStar (r.getCentre(), 5, r.getWidth() * 0.22f, r.getWidth() * 0.5f, 0.0f);
    return p;
}

juce::File favouritesFile()
{
    return ReggaeluxProcessor::userPresetFolder().getParentDirectory().getChildFile ("favoritos.txt");
}
} // namespace

//==============================================================================
struct PresetBrowser::CategoryModel : public juce::ListBoxModel
{
    explicit CategoryModel (PresetBrowser& b) : owner (b) {}
    int getNumRows() override { return owner.catRows.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (! juce::isPositiveAndBelow (row, owner.catRows.size())) return;
        auto r = juce::Rectangle<int> (0, 0, w, h).reduced (2, 1);
        if (selected)
        {
            g.setColour (col::raised);
            g.fillRoundedRectangle (r.toFloat(), 4.0f);
            g.setColour (col::lime);
            g.fillRect (r.getX(), r.getY() + 4, 2, r.getHeight() - 8);
        }
        const auto& name = owner.catRows[row];
        const bool special = row < 2 || name == kUser;
        g.setFont (font (11.5f, true));
        g.setColour (selected ? col::lime : (special ? col::light : col::light.withAlpha (0.82f)));
        g.drawText (name, r.withTrimmedLeft (12).withTrimmedRight (40), juce::Justification::centredLeft, true);
        g.setFont (monoFont (10.0f));
        g.setColour (selected ? col::lime : col::dim);
        g.drawText (juce::String (owner.catCounts[row]), r.withTrimmedRight (10), juce::Justification::centredRight, false);
        if (row == 1 || (row > 1 && owner.catRows[row - 1] == kFav))
        {
            g.setColour (col::gray);
            g.fillRect (8, h - 1, w - 16, 1);
        }
    }

    void selectedRowsChanged (int row) override
    {
        if (row < 0 || owner.syncing) return;
        owner.selectedCat = row;
        owner.applyFilter();
    }

    PresetBrowser& owner;
};

//==============================================================================
struct PresetBrowser::PresetModel : public juce::ListBoxModel
{
    explicit PresetModel (PresetBrowser& b) : owner (b) {}
    int getNumRows() override { return owner.shown.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (! juce::isPositiveAndBelow (row, owner.shown.size())) return;
        const int idx = owner.shown[row];
        const auto& name = owner.names[idx];
        const bool current = idx == owner.proc.currentPreset;
        auto r = juce::Rectangle<int> (0, 0, w, h).reduced (4, 1);

        if (selected || current)
        {
            g.setColour (selected ? col::raised : col::raised.withAlpha (0.6f));
            g.fillRoundedRectangle (r.toFloat(), 4.0f);
        }
        if (current)
        {
            g.setColour (col::lime);
            g.fillRect (r.getX(), r.getY() + 6, 2, r.getHeight() - 12);
        }

        // estrella de favorito (clic para marcar)
        const auto star = starPath ({ (float) r.getX() + 12.0f, (float) r.getCentreY() - 7.0f, 14.0f, 14.0f });
        if (owner.isFavourite (name)) { g.setColour (col::lime); g.fillPath (star); }
        else { g.setColour (col::gray.brighter (0.25f)); g.strokePath (star, juce::PathStrokeType (1.2f)); }

        const bool showCat = owner.selectedCat <= 1 || owner.search.getText().isNotEmpty();
        g.setFont (font (13.0f, true));
        g.setColour (current ? col::lime : col::light);
        g.drawText (name, r.withTrimmedLeft (40).withTrimmedRight (showCat ? 240 : 12), juce::Justification::centredLeft, true);

        if (showCat)
        {
            g.setFont (font (10.5f, true));
            g.setColour (col::dim);
            g.drawText (owner.cats[idx], r.withTrimmedRight (14).withLeft (r.getRight() - 230), juce::Justification::centredRight, true);
        }
    }

    void listBoxItemClicked (int row, const juce::MouseEvent& e) override
    {
        if (e.x < 36 && juce::isPositiveAndBelow (row, owner.shown.size()))
            owner.toggleFavourite (owner.names[owner.shown[row]]);
    }

    void selectedRowsChanged (int row) override
    {
        if (row >= 0 && ! owner.syncing) owner.loadRow (row);
    }

    void returnKeyPressed (int row) override { owner.loadRow (row); }

    PresetBrowser& owner;
};

//==============================================================================
PresetBrowser::PresetBrowser (ReggaeluxProcessor& p)
    : proc (p), catModel (std::make_unique<CategoryModel> (*this)), presetModel (std::make_unique<PresetModel> (*this))
{
    for (auto* lb : { &categories, &list })
    {
        lb->setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        lb->setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        lb->getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, col::gray.brighter (0.2f));
        lb->setMultipleSelectionEnabled (false);
        addAndMakeVisible (*lb);
    }
    categories.setModel (catModel.get());
    categories.setRowHeight (22);
    list.setModel (presetModel.get());
    list.setRowHeight (30);
    list.setWantsKeyboardFocus (true);

    search.setColour (juce::TextEditor::backgroundColourId, col::raised);
    search.setColour (juce::TextEditor::textColourId, col::light);
    search.setColour (juce::TextEditor::outlineColourId, col::gray);
    search.setColour (juce::TextEditor::focusedOutlineColourId, col::lime);
    search.setColour (juce::TextEditor::highlightColourId, col::lime.withAlpha (0.3f));
    search.setColour (juce::CaretComponent::caretColourId, col::lime);
    search.setTextToShowWhenEmpty (juce::String::fromUTF8 ("BUSCAR...  nombre o categoría  (ej: 808, piano, mexa, arp)"), col::dim);
    search.setIndents (12, 0);
    search.setJustification (juce::Justification::centredLeft);
    search.onTextChange = [this] { applyFilter(); };
    search.onEscapeKey = [this] { search.clear(); applyFilter(); list.grabKeyboardFocus(); };
    search.onReturnKey = [this] { if (shown.size() > 0) { list.selectRow (0); list.grabKeyboardFocus(); } };
    addAndMakeVisible (search);

    favButton.onClick = [this]
    {
        if (juce::isPositiveAndBelow (proc.currentPreset, names.size()))
            toggleFavourite (names[proc.currentPreset]);
    };
    randomButton.onClick = [this]
    {
        if (shown.isEmpty()) return;
        auto& rnd = juce::Random::getSystemRandom();
        int row = rnd.nextInt (shown.size());
        if (shown.size() > 1 && shown[row] == proc.currentPreset) row = (row + 1 + rnd.nextInt (shown.size() - 1)) % shown.size();
        list.selectRow (row);   // carga el preset
        list.scrollToEnsureRowIsOnscreen (row);
    };
    editButton.onClick = [this] { if (onEdit) onEdit(); };
    saveButton.onClick = [this] { if (onSave) onSave(); };
    folderButton.onClick = []
    {
        auto dir = ReggaeluxProcessor::userPresetFolder();
        dir.createDirectory();
        dir.startAsProcess();
    };
    for (auto* b : { &favButton, &randomButton, &editButton, &saveButton, &folderButton })
        addAndMakeVisible (b);

    loadFavourites();
    rebuild();
    lookAndFeelChanged();
}

PresetBrowser::~PresetBrowser()
{
    categories.setModel (nullptr);
    list.setModel (nullptr);
}

void PresetBrowser::lookAndFeelChanged()
{
    search.setFont (font (13.0f, false));
    search.applyFontToAllText (font (13.0f, false));
}

void PresetBrowser::visibilityChanged()
{
    if (isVisible())
    {
        timerCallback();
        startTimerHz (6);
    }
    else stopTimer();
}

void PresetBrowser::timerCallback()
{
    if (proc.getPresetNames().size() != knownCount) { rebuild(); return; }
    if (proc.currentPreset != knownCurrent || proc.currentPresetName != knownName)
    {
        knownCurrent = proc.currentPreset;
        knownName = proc.currentPresetName;
        syncSelection();
        repaint (rightPanel);
        favButton.setButtonText (juce::isPositiveAndBelow (proc.currentPreset, names.size()) && isFavourite (names[proc.currentPreset])
                                     ? "QUITAR DE FAVORITOS" : juce::String::fromUTF8 ("AÑADIR A FAVORITOS"));
    }
}

void PresetBrowser::rebuild()
{
    names = proc.getPresetNames();
    cats.clear();
    for (int i = 0; i < names.size(); ++i) cats.add (proc.presetCategory (i));
    knownCount = names.size();

    const auto previous = categoryKey();
    catRows.clearQuick();
    catRows.add (kAll);
    catRows.add (kFav);
    for (auto& c : rx::factoryCategories()) catRows.add (c);
    if (names.size() > proc.numFactoryPresets()) catRows.add (kUser);

    catCounts.clearQuick();
    for (auto& c : catRows)
    {
        int n = 0;
        for (int i = 0; i < names.size(); ++i)
            if (c == kAll || (c == kFav && isFavourite (names[i])) || cats[i] == c) ++n;
        catCounts.add (n);
    }
    selectedCat = juce::jmax (0, catRows.indexOf (previous));
    categories.updateContent();
    {
        const juce::ScopedValueSetter<bool> s (syncing, true);
        categories.selectRow (selectedCat);
    }
    knownCurrent = -2;
    applyFilter();
    repaint();
}

juce::String PresetBrowser::categoryKey() const
{
    return juce::isPositiveAndBelow (selectedCat, catRows.size()) ? catRows[selectedCat] : kAll;
}

juce::String PresetBrowser::fold (const juce::String& s)
{
    auto t = s.toUpperCase();
    const char* const from[] = { "Á", "À", "Ä", "É", "È", "Ë", "Í", "Ï", "Ó", "Ö", "Ú", "Ü", "Ñ",
                                 "á", "à", "ä", "é", "è", "ë", "í", "ï", "ó", "ö", "ú", "ü", "ñ" };
    const char* const to = "AAAEEEIIOOUUNAAAEEEIIOOUUN";
    for (int i = 0; i < 26; ++i)
        t = t.replace (juce::String::fromUTF8 (from[i]), juce::String::charToString ((juce::juce_wchar) to[i]));
    return t;
}

void PresetBrowser::applyFilter (bool keepScroll)
{
    const auto key = categoryKey();
    juce::StringArray words;
    words.addTokens (fold (search.getText().trim()), " ", "");
    words.removeEmptyStrings();

    shown.clearQuick();
    for (int i = 0; i < names.size(); ++i)
    {
        if (key == kFav ? ! isFavourite (names[i]) : (key != kAll && cats[i] != key)) continue;
        const auto hay = fold (names[i] + " " + cats[i]);
        bool ok = true;
        for (auto& w : words) if (! hay.contains (w)) { ok = false; break; }
        if (ok) shown.add (i);
    }

    const auto pos = list.getVerticalPosition();
    list.updateContent();
    syncSelection();
    if (keepScroll) list.setVerticalPosition (pos);
    repaint (centrePanel);
}

void PresetBrowser::syncSelection()
{
    const juce::ScopedValueSetter<bool> s (syncing, true);
    const int row = shown.indexOf (proc.currentPreset);
    if (row >= 0)
    {
        list.selectRow (row, true, true);
        list.scrollToEnsureRowIsOnscreen (row);
    }
    else list.deselectAllRows();
    list.repaint();
}

void PresetBrowser::loadRow (int row)
{
    if (! juce::isPositiveAndBelow (row, shown.size())) return;
    const int idx = shown[row];
    if (idx != proc.currentPreset) proc.loadPreset (idx);
    timerCallback();
}

void PresetBrowser::toggleFavourite (const juce::String& name)
{
    if (favourites.contains (name)) favourites.removeString (name);
    else favourites.add (name);
    saveFavourites();
    const int favRow = catRows.indexOf (kFav);
    int n = 0;
    for (auto& nm : names) if (isFavourite (nm)) ++n;
    catCounts.set (favRow, n);
    categories.repaintRow (favRow);
    applyFilter (true);
    knownCurrent = -2;
    timerCallback();
}

void PresetBrowser::loadFavourites()
{
    favourites.clear();
    favourites.addLines (favouritesFile().loadFileAsString());
    favourites.trim();
    favourites.removeEmptyStrings();
}

void PresetBrowser::saveFavourites() const
{
    auto f = favouritesFile();
    f.getParentDirectory().createDirectory();
    f.replaceWithText (favourites.joinIntoString ("\n"));
}

//==============================================================================
void PresetBrowser::paint (juce::Graphics& g)
{
    drawPanel (g, leftPanel);
    drawPanel (g, centrePanel);
    drawPanel (g, rightPanel);

    sectionTitle (g, juce::String::fromUTF8 ("CATEGORÍAS"), leftPanel.reduced (18, 0).withHeight (44));
    sectionTitle (g, "PRESETS", centrePanel.reduced (18, 0).withHeight (44));

    g.setFont (monoFont (10.0f));
    g.setColour (col::dim);
    g.drawText (juce::String (shown.size()) + " de " + juce::String (names.size()),
                centrePanel.reduced (18, 0).withHeight (44), juce::Justification::centredRight, false);

    // ficha del preset actual
    auto r = rightPanel.reduced (20, 0);
    sectionTitle (g, "PRESET ACTUAL", r.withHeight (44));
    const bool valid = juce::isPositiveAndBelow (proc.currentPreset, names.size());
    const auto cat = valid ? cats[proc.currentPreset] : juce::String();

    g.setFont (font (11.0f, true));
    g.setColour (col::lime);
    g.drawText (cat, r.getX(), 54, r.getWidth(), 18, juce::Justification::centredLeft, true);
    g.setFont (font (22.0f, true));
    g.setColour (col::light);
    g.drawFittedText (proc.currentPresetName, r.getX(), 74, r.getWidth(), 58, juce::Justification::topLeft, 2, 0.8f);

    g.setFont (monoFont (10.0f));
    g.setColour (col::dim);
    if (valid)
        g.drawText (juce::String::fromUTF8 ("Nº ") + juce::String (proc.currentPreset + 1) + " / " + juce::String (names.size())
                        + (proc.currentPreset >= proc.numFactoryPresets() ? juce::String::fromUTF8 ("   ·   TUYO") : juce::String::fromUTF8 ("   ·   DE FÁBRICA")),
                    r.getX(), 136, r.getWidth(), 16, juce::Justification::centredLeft, false);

    g.setColour (col::gray);
    g.fillRect (r.getX(), 164, r.getWidth(), 1);
    g.fillRect (r.getX(), 470, r.getWidth(), 1);

    // ayuda
    g.setFont (font (10.5f, false));
    const char* const tips[] = { "CLIC EN UN PRESET: SE CARGA AL INSTANTE",
                                 "FLECHAS ARRIBA / ABAJO: RECORRER Y PROBAR",
                                 "CLIC EN LA ESTRELLA: FAVORITO",
                                 "ESCRIBE PARA BUSCAR (SIN TILDES TAMBIÉN)",
                                 "ESC EN LA BÚSQUEDA: BORRAR" };
    int y = 486;
    for (auto* t : tips)
    {
        g.setColour (col::lime);
        g.fillEllipse ((float) r.getX(), (float) y + 6.0f, 4.0f, 4.0f);
        g.setColour (col::dim);
        g.drawText (juce::String::fromUTF8 (t), r.getX() + 12, y, r.getWidth() - 12, 16, juce::Justification::centredLeft, true);
        y += 24;
    }
}

void PresetBrowser::resized()
{
    categories.setBounds (leftPanel.reduced (8).withTrimmedTop (40));
    search.setBounds (centrePanel.getX() + 14, centrePanel.getY() + 44, centrePanel.getWidth() - 28, 34);
    list.setBounds (centrePanel.reduced (8).withTrimmedTop (82));

    auto r = rightPanel.reduced (20, 0);
    int y = 180;
    for (auto* b : { &favButton, &randomButton, &editButton, &saveButton, &folderButton })
    {
        b->setBounds (r.getX(), y, r.getWidth(), 38);
        y += 54;
    }
}
} // namespace ui
