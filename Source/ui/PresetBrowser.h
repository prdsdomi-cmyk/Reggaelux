#pragma once
#include "Widgets.h"

namespace ui
{
// Pestaña PRESETS: categorías a la izquierda, búsqueda + lista en el centro, ficha del preset a la derecha.
// Un clic carga el preset al instante (para probarlo con el teclado); ↑/↓ recorren la lista.
class PresetBrowser : public juce::Component, private juce::Timer
{
public:
    explicit PresetBrowser (ReggaeluxProcessor&);
    ~PresetBrowser() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

    std::function<void()> onEdit;   // "EDITAR EN SINTE"
    std::function<void()> onSave;   // "GUARDAR COMO…"

private:
    struct CategoryModel;
    struct PresetModel;

    void timerCallback() override;
    void rebuild();                       // lista de presets y categorías desde el procesador
    void applyFilter (bool keepScroll = false);
    void syncSelection();
    void loadRow (int row);
    void toggleFavourite (const juce::String& name);
    bool isFavourite (const juce::String& name) const { return favourites.contains (name); }
    void loadFavourites();
    void saveFavourites() const;
    juce::String categoryKey() const;
    static juce::String fold (const juce::String&);   // mayúsculas y sin tildes, para buscar

    ReggaeluxProcessor& proc;
    std::unique_ptr<CategoryModel> catModel;
    std::unique_ptr<PresetModel> presetModel;
    juce::ListBox categories, list;
    juce::TextEditor search;
    juce::TextButton favButton { "FAVORITO" }, randomButton { "ALEATORIO" }, editButton { "EDITAR EN SINTE" },
                     saveButton { "GUARDAR COMO..." }, folderButton { "ABRIR CARPETA" };

    juce::StringArray names, cats;        // todos los presets (fábrica + usuario), en orden del procesador
    juce::StringArray catRows;            // filas de la columna izquierda
    juce::Array<int> catCounts;
    juce::Array<int> shown;               // índices de preset visibles
    juce::StringArray favourites;
    int selectedCat = 0, knownCount = -1, knownCurrent = -2;
    juce::String knownName;
    bool syncing = false;
};
} // namespace ui
