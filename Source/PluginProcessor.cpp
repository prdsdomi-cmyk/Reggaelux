#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresets.h"

using namespace rx;

namespace
{
const float delayBeats[] = { 1.0f, 0.5f, 0.75f, 0.25f, 2.0f / 3.0f, 1.0f / 3.0f };
}

//==============================================================================
//==============================================================================
// Hilo que renderiza wavetables editadas (el último pedido gana).
struct ReggaeluxProcessor::Renderer : public juce::Thread
{
    explicit Renderer (ReggaeluxProcessor& o) : juce::Thread ("Reggaelux WT"), owner (o) { startThread(); }
    ~Renderer() override { signalThreadShouldExit(); event.signal(); stopThread (4000); }

    void post (int osc, WtModel m)
    {
        { std::lock_guard<std::mutex> l (lock); pending[osc] = std::make_unique<WtModel> (std::move (m)); }
        event.signal();
    }
    void cancel (int osc) { std::lock_guard<std::mutex> l (lock); pending[osc].reset(); }

    void run() override
    {
        while (! threadShouldExit())
        {
            event.wait (250);
            for (int o = 0; o < numOsc && ! threadShouldExit(); ++o)
            {
                std::unique_ptr<WtModel> job;
                { std::lock_guard<std::mutex> l (lock); job = std::move (pending[o]); }
                if (job == nullptr) continue;
                auto t = job->render();
                if (t == nullptr) continue;
                std::lock_guard<std::mutex> l (owner.modelLock);
                owner.ready[o] = std::move (t);
            }
        }
    }

    ReggaeluxProcessor& owner;
    std::mutex lock;
    std::unique_ptr<WtModel> pending[numOsc];
    juce::WaitableEvent event;
};

ReggaeluxProcessor::~ReggaeluxProcessor()
{
    stopTimer();
    renderer.reset();
}

ReggaeluxProcessor::ReggaeluxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "REGGAELUX", createLayout())
{
    formats.registerBasicFormats();
    const auto& d = dests();
    for (int i = 0; i < numDests; ++i)
    {
        destParams[(size_t) i] = apvts.getParameter (d[(size_t) i].id);
        jassert (destParams[(size_t) i] != nullptr);
        ranges[(size_t) i] = destParams[(size_t) i]->getNormalisableRange();
        ranges[(size_t) i].interval = 0.0f;
        modDisplay[(size_t) i].store (-1.0f);
    }
    block.ranges = ranges.data();

    auto P = [this] (const juce::String& id) { auto* r = apvts.getRawParameterValue (id); jassert (r != nullptr); return r; };
    for (int s = 0; s < numSlots; ++s) { cSlotSrc[s] = P (slotId (s, "src")); cSlotDst[s] = P (slotId (s, "dst")); cSlotAmt[s] = P (slotId (s, "amt")); }
    for (int o = 0; o < numOsc; ++o)
    {
        const auto p = "o" + juce::String (o + 1) + "_";
        cOscOn[o] = P (p + "on"); cOscWt[o] = P (p + "wt"); cOscUni[o] = P (p + "uni"); cOscDest[o] = P (p + "dest"); cOscSemi[o] = P (p + "semi");
    }
    for (int f = 0; f < numFilters; ++f)
    {
        const auto p = "f" + juce::String (f + 1) + "_";
        cFiltOn[f] = P (p + "on"); cFiltType[f] = P (p + "type"); cFiltKt[f] = P (p + "kt");
    }
    for (int e = 0; e < numEnv; ++e)
        for (int k = 0; k < 4; ++k)
            cEnv[e][k] = P ("e" + juce::String (e + 1) + "_" + juce::String::charToString ("adsr"[k]));
    for (int l = 0; l < numLfo; ++l)
    {
        const auto p = "l" + juce::String (l + 1) + "_";
        cLfo[l][0] = P (p + "shape"); cLfo[l][1] = P (p + "sync"); cLfo[l][2] = P (p + "mode"); cLfo[l][3] = P (p + "smooth"); cLfo[l][4] = P (p + "delay");
    }
    for (int m = 0; m < numMacros; ++m) cMacro[m] = P ("macro" + juce::String (m + 1));
    {
        const char* ids[8] = { "arp_on", "arp_latch", "arp_mode", "arp_rate", "arp_oct", "arp_gate", "arp_swing", "arp_rhythm" };
        for (int i = 0; i < 8; ++i) cArp[i] = P (ids[i]);
    }

    refreshUserPresets();
    applyFactoryPreset (0);
    renderer = std::make_unique<Renderer> (*this);
    startTimerHz (30);
}

bool ReggaeluxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
float ReggaeluxProcessor::paramNorm (const juce::String& id) const
{
    if (auto* p = apvts.getParameter (id)) return p->getValue();
    return 0.0f;
}

void ReggaeluxProcessor::setParam (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (v));
}

bool ReggaeluxProcessor::addModulation (int source, int dest)
{
    if (source <= 0 || dest < 0) return false;
    int freeSlot = -1;
    for (int s = 0; s < numSlots; ++s)
    {
        const int src = (int) cSlotSrc[s]->load();
        const int dst = (int) cSlotDst[s]->load() - 1;
        if (src == source && dst == dest) return false;
        if (freeSlot < 0 && (src == 0 || dst < 0)) freeSlot = s;
    }
    if (freeSlot < 0) return false;
    setParam (slotId (freeSlot, "src"), (float) source);
    setParam (slotId (freeSlot, "dst"), (float) (dest + 1));
    setParam (slotId (freeSlot, "amt"), 0.3f);
    return true;
}

void ReggaeluxProcessor::removeModulation (int slot)
{
    setParam (slotId (slot, "src"), 0.0f);
    setParam (slotId (slot, "dst"), 0.0f);
    setParam (slotId (slot, "amt"), 0.0f);
}

std::vector<ReggaeluxProcessor::ModRef> ReggaeluxProcessor::modsForDest (int dest) const
{
    std::vector<ModRef> out;
    for (int s = 0; s < numSlots; ++s)
    {
        const int src = (int) cSlotSrc[s]->load();
        const int dst = (int) cSlotDst[s]->load() - 1;
        if (src > 0 && dst == dest) out.push_back ({ s, src, cSlotAmt[s]->load() });
    }
    return out;
}

//==============================================================================
const Wavetable* ReggaeluxProcessor::tableForOsc (int o) const
{
    const int idx = (int) cOscWt[o]->load();
    if (idx == customTableIndex)
        if (auto* c = custom[o].load()) return c;
    const int b = idx == customTableIndex ? 0 : bankIndexForChoice (idx);
    return bank->tables[(size_t) juce::jlimit (0, (int) bank->tables.size() - 1, b)].get();
}

bool ReggaeluxProcessor::importWavetable (int o, const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr) return false;
    const int len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, 2048 * 256);
    juce::AudioBuffer<float> buf ((int) reader->numChannels, len);
    reader->read (&buf, 0, len, 0, true, true);
    auto frames = framesFromAudio (buf);
    if (frames.empty()) return false;
    setWavetableModel (o, WtModel::fromFrames (frames, file.getFileNameWithoutExtension().toUpperCase()), true);
    return true;
}

bool ReggaeluxProcessor::exportWavetable (int o, const juce::File& file) const
{
    const auto* t = tableForOsc (o);
    if (t == nullptr) return false;
    juce::AudioBuffer<float> buf (1, t->numFrames * Wavetable::size);
    for (int f = 0; f < t->numFrames; ++f)
        buf.copyFrom (0, f * Wavetable::size, t->table (f, 0), Wavetable::size);
    file.deleteFile();
    juce::WavAudioFormat fmt;
    std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (file), 44100.0, 1, 32, {}, 0));
    return w != nullptr && w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
}

juce::File ReggaeluxProcessor::userWavetableFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Reggaelux").getChildFile ("Wavetables");
}

WtModel ReggaeluxProcessor::getWavetableModel (int o) const
{
    std::lock_guard<std::mutex> l (modelLock);
    return models[o];
}

bool ReggaeluxProcessor::hasWavetableModel (int o) const
{
    std::lock_guard<std::mutex> l (modelLock);
    return ! models[o].empty();
}

int ReggaeluxProcessor::setWavetableModel (int o, WtModel m, bool sync, bool selectCustom)
{
    m.sort();
    if (m.empty()) return modelGen[o].load();
    {
        std::lock_guard<std::mutex> l (modelLock);
        models[o] = m;
        b64Valid[o] = false;
        ready[o].reset();
    }
    const int gen = ++modelGen[o];
    if (sync || renderer == nullptr)
    {
        if (renderer != nullptr) renderer->cancel (o);
        installTable (o, m.render());
    }
    else
    {
        renderer->post (o, std::move (m));
    }
    if (selectCustom && (int) cOscWt[o]->load() != customTableIndex)
        setParam ("o" + juce::String (o + 1) + "_wt", (float) customTableIndex);
    return gen;
}

void ReggaeluxProcessor::installTable (int o, std::unique_ptr<Wavetable> t)
{
    if (t == nullptr) return;
    std::lock_guard<std::mutex> l (installLock);
    auto old = std::move (liveTable[o]);
    liveTable[o] = std::move (t);
    custom[o].store (liveTable[o].get());
    if (old != nullptr) retired.push_back ({ std::move (old), blockCounter.load() });
    ++tableVer[o];
}

void ReggaeluxProcessor::installReadyTables()
{
    for (int o = 0; o < numOsc; ++o)
    {
        std::unique_ptr<Wavetable> t;
        { std::lock_guard<std::mutex> l (modelLock); t = std::move (ready[o]); }
        if (t != nullptr) installTable (o, std::move (t));
    }
}

void ReggaeluxProcessor::collectGarbage()
{
    // Una tabla retirada ya no la usa el audio si no hay bloque en curso, o si
    // desde que se retiró ya empezó y terminó un bloque completo.
    std::lock_guard<std::mutex> l (installLock);
    const bool idle = ! inBlock.load();
    const auto now = blockCounter.load();
    retired.erase (std::remove_if (retired.begin(), retired.end(),
                                   [idle, now] (const Retired& r) { return idle || now >= r.block + 2; }),
                   retired.end());
}

void ReggaeluxProcessor::timerCallback()
{
    installReadyTables();
    collectGarbage();
}

bool ReggaeluxProcessor::loadSample (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr) return false;
    auto sd = std::make_unique<SampleData>();
    const int len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 60.0));
    sd->buf.setSize ((int) juce::jmin (2u, reader->numChannels), len);
    reader->read (&sd->buf, 0, len, 0, true, true);
    sd->sr = reader->sampleRate;
    sd->name = file.getFileNameWithoutExtension();
    sample.store (sd.get());
    keepSamples.push_back (std::move (sd));
    samplePath = file.getFullPathName();
    setParam ("smp_type", 2.0f);
    setParam ("smp_on", 1.0f);
    return true;
}

const rx::SampleData* ReggaeluxProcessor::activeSamplerData() const
{
    const int t = (int) raw ("smp_type");
    if (t == 2) return sample.load();
    if (t >= rx::firstFactorySampleChoice) return sampleBank->get (t - rx::firstFactorySampleChoice);
    return nullptr;
}

juce::String ReggaeluxProcessor::sampleName() const
{
    if (auto* s = sample.load()) return s->name;
    return {};
}

//==============================================================================
juce::StringArray ReggaeluxProcessor::getPresetNames() const
{
    juce::StringArray n;
    for (auto& p : rx::factoryPresets()) n.add (U (p.name));
    for (auto& f : userPresets) n.add (f.getFileNameWithoutExtension());
    return n;
}

int ReggaeluxProcessor::numFactoryPresets() const { return (int) rx::factoryPresets().size(); }

int ReggaeluxProcessor::getNumPrograms()    { return numFactoryPresets(); }
int ReggaeluxProcessor::getCurrentProgram() { return juce::isPositiveAndBelow (currentPreset, numFactoryPresets()) ? currentPreset : 0; }

void ReggaeluxProcessor::setCurrentProgram (int index)
{
    // el host puede re-enviar el programa actual al cargar un proyecto: no pisar el sonido guardado
    if (juce::isPositiveAndBelow (index, numFactoryPresets()) && index != currentPreset)
        loadPreset (index);
}

const juce::String ReggaeluxProcessor::getProgramName (int index)
{
    if (! juce::isPositiveAndBelow (index, numFactoryPresets())) return {};
    const auto& p = rx::factoryPresets()[(size_t) index];
    return U (p.category) + " - " + U (p.name);
}

juce::String ReggaeluxProcessor::presetCategory (int index) const
{
    const auto& f = rx::factoryPresets();
    if (index >= 0 && index < (int) f.size()) return U (f[(size_t) index].category);
    return "MIS PRESETS";
}

juce::File ReggaeluxProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Reggaelux").getChildFile ("Presets");
}

void ReggaeluxProcessor::refreshUserPresets()
{
    userPresets.clear();
    auto dir = userPresetFolder();
    if (dir.isDirectory())
        for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.rglx"))
            userPresets.add (f);
    std::sort (userPresets.begin(), userPresets.end(),
               [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareIgnoreCase (b.getFileName()) < 0; });
}

void ReggaeluxProcessor::applyFactoryPreset (int index)
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != "volume")
                rp->setValueNotifyingHost (rp->getDefaultValue());
    PresetBuilder b { *this };
    rx::factoryPresets()[(size_t) index].fn (b);
}

void ReggaeluxProcessor::loadPreset (int index)
{
    const int nf = numFactoryPresets();
    if (index < 0 || index >= nf + userPresets.size()) return;

    if (index < nf)
    {
        applyFactoryPreset (index);
        currentPresetName = U (rx::factoryPresets()[(size_t) index].name);
    }
    else
    {
        const auto file = userPresets[index - nf];
        if (auto xml = juce::XmlDocument::parse (file))
            if (xml->hasTagName (apvts.state.getType()))
            {
                const float vol = raw ("volume");
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                setParam ("volume", vol);
                reloadAssetsFromState();
            }
        currentPresetName = file.getFileNameWithoutExtension();
    }
    currentPreset = index;
    presetChanged = true;
}

bool ReggaeluxProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto dir = userPresetFolder();
    dir.createDirectory();
    auto state = apvts.copyState();
    writeAssetsToState (state);
    state.setProperty ("preset", clean, nullptr);
    auto xml = state.createXml();
    const auto file = dir.getChildFile (clean + ".rglx");
    if (xml == nullptr || ! xml->writeTo (file)) return false;
    refreshUserPresets();
    currentPresetName = clean;
    currentPreset = getPresetNames().indexOf (clean);
    return true;
}

void ReggaeluxProcessor::writeAssetsToState (juce::ValueTree& state) const
{
    for (int o = 0; o < numOsc; ++o)
    {
        const auto n = juce::String (o + 1);
        state.removeProperty ("wt" + n, nullptr);
        std::lock_guard<std::mutex> l (modelLock);
        if (models[o].empty()) { state.removeProperty ("wtm" + n, nullptr); continue; }
        if (! b64Valid[o]) { modelB64[o] = models[o].toBase64(); b64Valid[o] = true; }
        state.setProperty ("wtm" + n, modelB64[o], nullptr);
    }
    state.setProperty ("sample", samplePath, nullptr);
}

void ReggaeluxProcessor::reloadAssetsFromState()
{
    for (int o = 0; o < numOsc; ++o)
    {
        const auto n = juce::String (o + 1);
        const juce::String b64 = apvts.state.getProperty ("wtm" + n).toString();
        if (b64.isNotEmpty())
        {
            bool same;
            { std::lock_guard<std::mutex> l (modelLock); same = b64Valid[o] && modelB64[o] == b64; }
            if (! same)
            {
                auto m = WtModel::fromBase64 (b64);
                if (! m.empty())
                {
                    setWavetableModel (o, std::move (m), true, false);
                    std::lock_guard<std::mutex> l (modelLock);
                    modelB64[o] = b64;
                    b64Valid[o] = true;
                }
            }
            continue;
        }
        // formato anterior: ruta a un .wav
        const juce::String path = apvts.state.getProperty ("wt" + n).toString();
        const int wtIndex = (int) raw (("o" + n + "_wt").toRawUTF8());
        if (path.isNotEmpty() && juce::File (path).existsAsFile())
        {
            importWavetable (o, juce::File (path));
            setParam ("o" + n + "_wt", (float) wtIndex);
        }
    }
    const juce::String sp = apvts.state.getProperty ("sample").toString();
    if (sp.isNotEmpty() && sp != samplePath && juce::File (sp).existsAsFile())
    {
        const float type = raw ("smp_type"), on = raw ("smp_on");
        loadSample (juce::File (sp));
        setParam ("smp_type", type);
        setParam ("smp_on", on);
    }
}

//==============================================================================
void ReggaeluxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    block.sr = sampleRate;
    engine.prepare (sampleRate);
    midiCollector.reset (sampleRate);
    arp.reset();

    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    comp.prepare (spec); comp.setAttack (5.0f); comp.setRelease (120.0f);
    eqLow.prepare (spec); eqMid.prepare (spec); eqHigh.prepare (spec);
    for (auto& c : eqCache) c = 99.0f;
    expander.prepare (spec); expander.setAttack (2.0f); expander.setRelease (80.0f);
    chorus.prepare (spec); flanger.prepare (spec); phaser.prepare (spec); reverb.prepare (spec);
    comp.reset(); eqLow.reset(); eqMid.reset(); eqHigh.reset(); expander.reset();
    chorus.reset(); flanger.reset(); phaser.reset(); reverb.reset();

    const auto len = (size_t) (sampleRate * 2.5) + 8;
    delayL.assign (len, 0.0f);
    delayR.assign (len, 0.0f);
    delayW = 0; delayLpL = delayLpR = 0; delaySmoothed = 0;
    duckGain = 1.0f;
    volume.reset (sampleRate, 0.03);
    volume.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (raw ("volume")));
}

void ReggaeluxProcessor::fillBlock()
{
    auto& b = block;
    for (int d = 0; d < numDests; ++d)
    {
        b.baseNorm[d] = destParams[(size_t) d]->getValue();
        b.baseReal[d] = ranges[(size_t) d].convertFrom0to1 (b.baseNorm[d]);
        b.modded[d] = false;
    }
    // valores reales con la granularidad del parámetro (p. ej. semitonos enteros)
    for (int o = 0; o < numOsc; ++o) b.baseReal[oscDest (o, kSemi)] = cOscSemi[o]->load();

    b.numActive = 0;
    for (int s = 0; s < numSlots; ++s)
    {
        const int src = (int) cSlotSrc[s]->load();
        const int dst = (int) cSlotDst[s]->load() - 1;
        const float amt = cSlotAmt[s]->load();
        if (src > 0 && src < numSrc && dst >= 0 && dst < numDests && std::abs (amt) > 1.0e-4f)
        {
            b.slots[b.numActive++] = { src, dst, amt };
            b.modded[dst] = true;
        }
    }

    for (int o = 0; o < numOsc; ++o)
    {
        b.osc[o].on = cOscOn[o]->load() > 0.5f;
        b.osc[o].uni = (int) cOscUni[o]->load();
        b.osc[o].route = (int) cOscDest[o]->load();
        b.osc[o].table = tableForOsc (o);
    }
    b.smp.on = raw ("smp_on") > 0.5f;
    b.smp.type = (int) raw ("smp_type");
    b.smp.loop = raw ("smp_loop") > 0.5f;
    b.smp.route = (int) raw ("smp_dest");
    b.smp.data = activeSamplerData();
    b.smp.tune = raw ("smp_tune");
    b.smp.start = raw ("smp_start");
    b.smp.key = raw ("smp_key") > 0.5f;
    b.smp.oneShot = raw ("smp_1shot") > 0.5f;

    for (int f = 0; f < numFilters; ++f)
    {
        b.filt[f].on = cFiltOn[f]->load() > 0.5f;
        b.filt[f].type = (int) cFiltType[f]->load();
        b.filt[f].kt = cFiltKt[f]->load();
    }
    b.serial = raw ("f_route") > 0.5f;

    for (int e = 0; e < numEnv; ++e)
        b.env[e] = { cEnv[e][0]->load(), cEnv[e][1]->load(), cEnv[e][2]->load(), cEnv[e][3]->load() };
    for (int l = 0; l < numLfo; ++l)
    {
        b.lfo[l].shape = (int) cLfo[l][0]->load();
        b.lfo[l].sync = (int) cLfo[l][1]->load();
        b.lfo[l].mode = (int) cLfo[l][2]->load();
        b.lfo[l].smooth = cLfo[l][3]->load();
        b.lfo[l].delay = cLfo[l][4]->load();
    }
    b.voices = (int) raw ("voices");
    b.glide = raw ("glide");
    b.legato = raw ("legato") > 0.5f;
    b.bendRange = (int) raw ("bend");
    b.velSens = raw ("velsens");
    for (int m = 0; m < numMacros; ++m) b.macros[m] = cMacro[m]->load();
}

void ReggaeluxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0) return;
    inBlock.store (true);
    buffer.clear();

    midiCollector.removeNextBlockOfMessages (midi, n);
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    // al cambiar de preset se sueltan todas las notas: nada se queda pegado entre sonidos distintos
    if (presetChanged.exchange (false))
    {
        juce::MidiBuffer fresh;
        fresh.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        for (const auto m : midi) if (! m.getMessage().isNoteOff()) fresh.addEvent (m.getMessage(), m.samplePosition);
        midi.swapWith (fresh);
    }

    // tempo del host
    block.bpm = 120.0; block.playing = false; block.hasPpq = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto bpm = p->getBpm()) block.bpm = *bpm;
            if (auto q = p->getPpqPosition()) { block.ppq = *q; block.hasPpq = true; }
            block.playing = p->getIsPlaying();
        }
    if (! block.hasPpq) block.ppq = freePpq;

    // arpegiador: con el transporte parado corre con su propio reloj
    {
        rx::ArpSettings as;
        as.on      = cArp[0]->load() > 0.5f;
        as.latch   = cArp[1]->load() > 0.5f;
        as.mode    = (int) cArp[2]->load();
        as.rate    = (int) cArp[3]->load();
        as.octaves = (int) cArp[4]->load();
        as.gate    = cArp[5]->load();
        as.swing   = cArp[6]->load();
        as.rhythm  = (int) cArp[7]->load();
        const bool hostClock = block.hasPpq && block.playing;
        arp.process (midi, n, sr, block.bpm, hostClock ? block.ppq : arpFreePpq, as);
        arpFreePpq = hostClock ? block.ppq + n * block.bpm / (60.0 * sr) : arpFreePpq + n * block.bpm / (60.0 * sr);
    }

    fillBlock();

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (0, n, meta.samplePosition);
        if (t > pos) { engine.render (L + pos, R + pos, t - pos, block, pos); pos = t; }
        engine.handle (meta.getMessage(), block);
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos, block, pos);

    // ---- modulación global (efectos) con la última voz ----
    float src[numSrc] {};
    const auto* lv = engine.lastActiveVoice();
    if (lv != nullptr) std::copy (lv->src, lv->src + numSrc, src);
    src[sModW] = engine.modWheel;
    src[sPress] = juce::jmax (src[sPress], engine.chanPressure);
    for (int m = 0; m < numMacros; ++m) src[sMacro1 + m] = block.macros[m];

    float gval[numDests];
    float gnorm[numDests];
    for (int d = numVoiceDests; d < numDests; ++d) { gnorm[d] = block.baseNorm[d]; gval[d] = block.baseReal[d]; }
    for (int s = 0; s < block.numActive; ++s)
        if (block.slots[s].dst >= numVoiceDests)
            gnorm[block.slots[s].dst] += block.slots[s].amt * src[block.slots[s].src];
    for (int d = numVoiceDests; d < numDests; ++d)
    {
        if (block.modded[d])
        {
            gnorm[d] = juce::jlimit (0.0f, 1.0f, gnorm[d]);
            gval[d] = ranges[(size_t) d].convertFrom0to1 (gnorm[d]);
        }
        modDisplay[(size_t) d].store (block.modded[d] ? gnorm[d] : -1.0f);
    }
    for (int d = 0; d < numVoiceDests; ++d)
        modDisplay[(size_t) d].store (block.modded[d] && lv != nullptr ? lv->modNorm[d] : -1.0f);
    activeVoices.store (engine.activeCount());

    applyEffects (buffer, gval, n);

    if (! block.hasPpq) freePpq += n * block.bpm / (60.0 * sr);
}

void ReggaeluxProcessor::applyEffects (juce::AudioBuffer<float>& buffer, const float* g, int n)
{
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), 2, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (blk);

    // distorsión
    if (raw ("dist_on") > 0.5f)
    {
        const float drive = g[gDistDrive], mix = g[gDistMix];
        const int type = (int) raw ("dist_type");
        const float gain = 1.0f + drive * drive * 30.0f;
        const float comp = 1.0f / std::pow (gain, 0.35f);
        const float bits = std::exp2 (16.0f - 13.0f * drive);
        const int hold = 1 + (int) (drive * 24.0f);
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            switch (type)
            {
                case 1:  l = juce::jlimit (-1.0f, 1.0f, l * gain) * comp; r = juce::jlimit (-1.0f, 1.0f, r * gain) * comp; break;
                case 2:  l = std::sin (juce::jlimit (-12.0f, 12.0f, l * gain) * 1.5708f) * comp; r = std::sin (juce::jlimit (-12.0f, 12.0f, r * gain) * 1.5708f) * comp; break;
                case 3:
                    if (++crushCount >= hold) { crushCount = 0; crushHoldL = std::round (l * bits) / bits; crushHoldR = std::round (r * bits) / bits; }
                    l = crushHoldL; r = crushHoldR;
                    break;
                default: l = std::tanh (l * gain) * comp; r = std::tanh (r * gain) * comp; break;
            }
            L[i] += (l - L[i]) * mix;
            R[i] += (r - R[i]) * mix;
        }
    }

    // compresor
    if (raw ("comp_on") > 0.5f)
    {
        comp.setThreshold (g[gCompThr]);
        comp.setRatio (raw ("comp_ratio"));
        comp.process (ctx);
        buffer.applyGain (juce::Decibels::decibelsToGain (raw ("comp_gain")));
    }

    // EQ
    if (raw ("eq_on") > 0.5f)
    {
        const float lo = g[gEqLow], mid = raw ("eq_mid"), hi = g[gEqHigh];
        using Coefs = juce::dsp::IIR::Coefficients<float>;
        if (std::abs (lo - eqCache[0]) > 0.05f)  { *eqLow.state  = *Coefs::makeLowShelf  (sr, 120.0, 0.707f, juce::Decibels::decibelsToGain (lo));  eqCache[0] = lo; }
        if (std::abs (mid - eqCache[1]) > 0.05f) { *eqMid.state  = *Coefs::makePeakFilter (sr, 1200.0, 0.8f, juce::Decibels::decibelsToGain (mid)); eqCache[1] = mid; }
        if (std::abs (hi - eqCache[2]) > 0.05f)  { *eqHigh.state = *Coefs::makeHighShelf (sr, 8000.0, 0.707f, juce::Decibels::decibelsToGain (hi)); eqCache[2] = hi; }
        eqLow.process (ctx); eqMid.process (ctx); eqHigh.process (ctx);
    }

    // expander
    if (raw ("exp_on") > 0.5f)
    {
        expander.setThreshold (raw ("exp_thr"));
        expander.setRatio (raw ("exp_ratio"));
        expander.process (ctx);
    }

    // chorus
    if (raw ("cho_on") > 0.5f && g[gChoMix] > 0.001f)
    {
        chorus.setRate (0.15f + raw ("cho_rate") * 3.0f);
        chorus.setDepth (0.1f + raw ("cho_depth") * 0.5f);
        chorus.setCentreDelay (12.0f);
        chorus.setFeedback (0.0f);
        chorus.setMix (g[gChoMix] * 0.7f);
        chorus.process (ctx);
    }

    // flanger
    if (raw ("fla_on") > 0.5f && g[gFlaMix] > 0.001f)
    {
        flanger.setRate (0.05f + raw ("fla_rate") * 2.0f);
        flanger.setDepth (0.9f);
        flanger.setCentreDelay (2.2f);
        flanger.setFeedback (raw ("fla_fb"));
        flanger.setMix (g[gFlaMix] * 0.5f);
        flanger.process (ctx);
    }

    // phaser
    if (raw ("pha_on") > 0.5f && g[gPhaMix] > 0.001f)
    {
        phaser.setRate (0.05f + raw ("pha_rate") * 4.0f);
        phaser.setDepth (0.8f);
        phaser.setCentreFrequency (900.0f);
        phaser.setFeedback (raw ("pha_fb"));
        phaser.setMix (g[gPhaMix]);
        phaser.process (ctx);
    }

    // delay ping-pong sincronizado
    if (raw ("dly_on") > 0.5f)
    {
        const int dlen = (int) delayL.size();
        const float fb = g[gDlyFb], mix = g[gDlyMix];
        const float target = juce::jlimit (16.0f, (float) (dlen - 4),
                                           (float) (delayBeats[juce::jlimit (0, 5, (int) raw ("dly_time"))] * 60.0 / block.bpm * sr));
        if (delaySmoothed <= 0.0f) delaySmoothed = target;
        for (int i = 0; i < n; ++i)
        {
            delaySmoothed += 0.0005f * (target - delaySmoothed);
            int rd = delayW - (int) delaySmoothed;
            if (rd < 0) rd += dlen;
            const float dL = delayL[(size_t) rd], dR = delayR[(size_t) rd];
            delayLpL += 0.4f * (dR - delayLpL);
            delayLpR += 0.4f * (dL - delayLpR);
            delayL[(size_t) delayW] = 0.5f * (L[i] + R[i]) + fb * delayLpL;
            delayR[(size_t) delayW] = delayLpR;
            if (++delayW >= dlen) delayW = 0;
            L[i] += mix * dL;
            R[i] += mix * dR;
        }
    }

    // reverb
    if (raw ("rev_on") > 0.5f && g[gRevMix] > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = g[gRevSize];
        rp.damping = raw ("rev_damp");
        rp.wetLevel = g[gRevMix] * 0.6f;
        rp.dryLevel = 1.0f - g[gRevMix] * 0.4f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.process (ctx);
    }

    // dembow + volumen + limitador suave + medidores
    const float dembow = raw ("dem_on") > 0.5f ? g[gDemAmt] : 0.0f;
    const bool duckOn = dembow > 0.001f && (block.playing || ! block.hasPpq);
    const double beatsPerSample = block.bpm / (60.0 * sr);
    volume.setTargetValue (juce::Decibels::decibelsToGain (g[gVolume]));
    float pkL = 0.0f, pkR = 0.0f;
    int sp = scopePos.load (std::memory_order_relaxed);

    auto limit = [] (float x)
    {
        const float a = std::abs (x);
        if (a <= 0.7f) return x;
        const float y = 0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f);
        return x < 0 ? -y : y;
    };

    for (int i = 0; i < n; ++i)
    {
        float target = 1.0f;
        if (duckOn)
        {
            const double bt = block.ppq + i * beatsPerSample;
            const double kickT = bt - std::floor (bt);
            double c = std::fmod (bt, 2.0); if (c < 0) c += 2.0;
            const double snareT = c >= 1.5 ? c - 1.5 : (c >= 0.75 ? c - 0.75 : c + 0.5);
            target = 1.0f - dembow * juce::jmax ((float) std::exp (-kickT * 5.0), 0.6f * (float) std::exp (-snareT * 7.0));
        }
        duckGain += 0.012f * (target - duckGain);
        const float gn = duckGain * volume.getNextValue();
        L[i] = limit (L[i] * gn);
        R[i] = limit (R[i] * gn);
        pkL = juce::jmax (pkL, std::abs (L[i]));
        pkR = juce::jmax (pkR, std::abs (R[i]));
        scope[(size_t) sp] = 0.5f * (L[i] + R[i]);
        sp = (sp + 1) & (scopeSize - 1);
    }
    scopePos.store (sp, std::memory_order_relaxed);
    meterL.store (juce::jmax (pkL, meterL.load() * 0.85f));
    meterR.store (juce::jmax (pkR, meterR.load() * 0.85f));
    ++blockCounter;
    inBlock.store (false);
}

//==============================================================================
void ReggaeluxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    writeAssetsToState (state);
    state.setProperty ("preset", currentPresetName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ReggaeluxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPresetName = apvts.state.getProperty ("preset", "INIT").toString();
            currentPreset = getPresetNames().indexOf (currentPresetName);
            reloadAssetsFromState();
        }
}

juce::AudioProcessorEditor* ReggaeluxProcessor::createEditor() { return new ReggaeluxEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReggaeluxProcessor(); }
