#include "PluginEditor.h"
#include "FactoryPresets.h"

using namespace ui;

ReggaeluxContent::ReggaeluxContent (ReggaeluxProcessor& p)
    : proc (p), meter (p),
      synthPage (p), fxPage (p), matrixPage (p), settingsPage (p), browser (p), wtEditor (p),
      pitchWheel (p, true), modWheel (p, false),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    const char* names[] = { "SINTE", "EFECTOS", "MATRIZ", "AJUSTES", "PRESETS" };
    for (int i = 0; i < 5; ++i)
    {
        auto* b = tabs.add (new juce::TextButton (names[i]));
        b->getProperties().set ("tab", true);
        b->onClick = [this, i] { showPage (i); };
        addAndMakeVisible (b);
    }

    prev.onClick = [this]
    {
        const int n = proc.getPresetNames().size();
        proc.loadPreset ((juce::jmax (0, proc.currentPreset) - 1 + n) % n);
    };
    next.onClick = [this]
    {
        const int n = proc.getPresetNames().size();
        proc.loadPreset ((proc.currentPreset + 1) % n);
    };
    save.onClick = [this] { savePresetDialog(); };
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0 && id - 1 != proc.currentPreset) proc.loadPreset (id - 1);
    };
    for (auto* c : { (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &save, (juce::Component*) &presetBox,
                     (juce::Component*) &meter })
        addAndMakeVisible (c);

    pages[0] = &synthPage; pages[1] = &fxPage; pages[2] = &matrixPage; pages[3] = &settingsPage; pages[4] = &browser;
    browser.onEdit = [this] { showPage (0); };
    browser.onSave = [this] { savePresetDialog(); };
    for (auto* pg : pages) addChildComponent (pg);
    addChildComponent (wtEditor);
    wtEditor.onClose = [this] { closeWavetableEditor(); };

    addAndMakeVisible (pitchWheel);
    addAndMakeVisible (modWheel);

    keyboard.setAvailableRange (24, 96);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, col::light);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, col::black);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xffc9c6bf));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, col::lime);
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, col::lime.withAlpha (0.3f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, juce::Colour (0x00000000));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (keyboard);

    showPage (0);
    refreshPresets();
    startTimerHz (4);
    setSize (W, H);
}

ReggaeluxContent::~ReggaeluxContent() { setLookAndFeel (nullptr); }

void ReggaeluxContent::openWavetableEditor (int osc)
{
    showPage (0);
    wtEditor.open (osc);
    wtEditor.setVisible (true);
    wtEditor.toFront (true);
    wtEditor.grabKeyboardFocus();
}

void ReggaeluxContent::closeWavetableEditor()
{
    wtEditor.setVisible (false);
}

void ReggaeluxContent::showPage (int index)
{
    if (wtEditor.isVisible()) wtEditor.setVisible (false);
    for (int i = 0; i < 5; ++i)
    {
        pages[i]->setVisible (i == index);
        tabs[i]->setToggleState (i == index, juce::dontSendNotification);
    }
}

void ReggaeluxContent::refreshPresets()
{
    const auto names = proc.getPresetNames();
    const int nf = proc.numFactoryPresets();
    presetBox.clear (juce::dontSendNotification);
    // de fábrica: un submenú por categoría
    auto* root = presetBox.getRootMenu();
    for (auto& cat : rx::factoryCategories())
    {
        juce::PopupMenu sub;
        int count = 0;
        for (int i = 0; i < nf; ++i)
            if (proc.presetCategory (i) == cat) { sub.addItem (i + 1, names[i]); ++count; }
        root->addSubMenu (cat + "  (" + juce::String (count) + ")", sub);
    }
    if (names.size() > nf)
    {
        presetBox.addSectionHeading ("MIS PRESETS");
        for (int i = nf; i < names.size(); ++i) presetBox.addItem (names[i], i + 1);
    }
    presetCount = names.size();
    shownPreset = {};
    timerCallback();
}

void ReggaeluxContent::timerCallback()
{
    if (proc.getPresetNames().size() != presetCount) { refreshPresets(); return; }
    if (proc.currentPresetName != shownPreset)
    {
        shownPreset = proc.currentPresetName;
        if (proc.currentPreset >= 0) presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
        else presetBox.setText (shownPreset, juce::dontSendNotification);
        presetBox.name = shownPreset;
        presetBox.category = proc.currentPreset >= 0 && proc.currentPreset < proc.numFactoryPresets()
                                 ? proc.presetCategory (proc.currentPreset)
                                 : (proc.currentPreset >= 0 ? juce::String ("MIS PRESETS") : juce::String());
        presetBox.repaint();
    }
}

void ReggaeluxContent::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("GUARDAR PRESET", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", proc.currentPresetName);
    w->addButton ("GUARDAR", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<ReggaeluxContent> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1 && safe->proc.saveUserPreset (w->getTextEditorContents ("name")))
            safe->refreshPresets();
    }), true);
}

void ReggaeluxContent::paint (juce::Graphics& g)
{
    const float Wf = (float) W;
    g.fillAll (col::black);

    // cabecera
    g.setFont (font (21.0f, true));
    g.setColour (col::light);
    drawSpaced (g, "REGGAELUX", { 22.0f, 14.0f, 200.0f, 30.0f }, 3.5f, juce::Justification::centredLeft);
    g.setColour (col::lime);
    g.fillRect (198.0f, 19.0f, 2.0f, 20.0f);
    g.setFont (font (10.0f, true));
    g.setColour (col::dim);
    drawSpaced (g, "PERREO LABS", { 210.0f, 14.0f, 140.0f, 30.0f }, 2.2f, juce::Justification::centredLeft);
    g.setColour (col::gray);
    g.drawHorizontalLine (57, 0.0f, Wf);

    // teclado
    g.setColour (col::dark);
    g.fillRect (0.0f, 704.0f, Wf, (float) H - 704.0f);
    g.setColour (col::gray);
    g.drawHorizontalLine (704, 0.0f, Wf);
}

void PresetBox::paintOverChildren (juce::Graphics& g)
{
    auto r = getLocalBounds().reduced (10, 0).withTrimmedRight (16);
    juce::GlyphArrangement ga;
    auto f1 = ui::font (10.5f, true), f2 = ui::font (13.0f, true);
    float x = (float) r.getX();
    if (category.isNotEmpty())
    {
        g.setFont (f1);
        g.setColour (ui::col::lime);
        const auto cw = juce::GlyphArrangement::getStringWidth (f1, category);
        g.drawText (category, juce::Rectangle<float> (x, 0.0f, cw + 2.0f, (float) getHeight()), juce::Justification::centredLeft, false);
        x += cw + 10.0f;
    }
    g.setFont (f2);
    g.setColour (ui::col::light);
    g.drawText (name, juce::Rectangle<float> (x, 0.0f, (float) r.getRight() - x, (float) getHeight()), juce::Justification::centredLeft, true);
}

void ReggaeluxContent::resized()
{
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (368 + i * 86, 12, 82, 34);
    prev.setBounds (804, 13, 30, 32);
    presetBox.setBounds (838, 13, 300, 32);
    next.setBounds (1142, 13, 30, 32);
    save.setBounds (1180, 13, 84, 32);
    meter.setBounds (1276, 15, 110, 28);

    for (auto* pg : pages) pg->setBounds (0, 62, W, 640);
    wtEditor.setBounds (0, 62, W, 640);

    pitchWheel.setBounds (12, 708, 32, 76);
    modWheel.setBounds (48, 708, 32, 76);
    keyboard.setBounds (90, 709, W - 98, 75);
    keyboard.setKeyWidth ((float) (W - 98) / 43.0f);
}

//==============================================================================
ReggaeluxEditor::ReggaeluxEditor (ReggaeluxProcessor& p) : AudioProcessorEditor (&p), content (p)
{
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (980, 551, 2520, 1418);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) ReggaeluxContent::W / ReggaeluxContent::H);
    setSize (1260, 709);
}

void ReggaeluxEditor::resized()
{
    const float s = (float) getWidth() / (float) ReggaeluxContent::W;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, ReggaeluxContent::W, ReggaeluxContent::H);
    // por debajo del tamaño de diseño, el texto pequeño compensa parte de la reducción
    ui::setTextBoost (s < 1.0f ? std::pow (1.0f / s, 0.6f) : 1.0f);
    content.sendLookAndFeelChange();   // los combos y etiquetas recalculan su fuente
    content.repaint();
}
