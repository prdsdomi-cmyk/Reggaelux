#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <mutex>
#include "Params.h"
#include "dsp/Synth.h"
#include "dsp/Samples.h"
#include "dsp/WtModel.h"

class ReggaeluxProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;

    ReggaeluxProcessor();
    ~ReggaeluxProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Reggaelux"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    // los presets de fábrica también se ven en el menú de presets del DAW (FL Studio, Cubase, Reaper…)
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- Presets ----
    juce::StringArray getPresetNames() const;
    int numFactoryPresets() const;
    juce::String presetCategory (int index) const;   // categoría de fábrica o "MIS PRESETS"
    void loadPreset (int index);
    bool saveUserPreset (const juce::String& name);
    void refreshUserPresets();
    static juce::File userPresetFolder();
    int currentPreset = 0;
    juce::String currentPresetName { "INIT" };

    // ---- Wavetables y muestras ----
    const rx::Wavetable* tableForOsc (int osc) const;
    bool importWavetable (int osc, const juce::File& file);
    bool exportWavetable (int osc, const juce::File& file) const;
    // Editor de wavetables. El modelo vive aquí; el render se hace en otro hilo
    // (sync = true lo hace en el hilo que llama, p. ej. al cargar estado).
    rx::WtModel getWavetableModel (int osc) const;
    bool hasWavetableModel (int osc) const;
    int setWavetableModel (int osc, rx::WtModel model, bool sync = false, bool selectCustom = true);
    int modelGeneration (int osc) const { return modelGen[osc].load(); }
    int tableVersion (int osc) const { return tableVer[osc].load(); }
    void installReadyTables();   // hilo de mensajes (lo llama el timer)
    void collectGarbage();       // hilo de mensajes
    static juce::File userWavetableFolder();
    bool loadSample (const juce::File& file);
    juce::String sampleName() const;
    const rx::SampleData* currentSample() const { return sample.load(); }   // nunca se libera (keepSamples)
    const rx::SampleData* activeSamplerData() const;   // lo que suena en el sampler ahora (archivo o fábrica)
    void waitForFactorySamples() const { sampleBank->waitUntilReady(); }

    // ---- Modulación ----
    bool addModulation (int source, int dest);
    void removeModulation (int slot);
    struct ModRef { int slot, src; float amt; };
    std::vector<ModRef> modsForDest (int dest) const;
    float paramNorm (const juce::String& id) const;
    void setParam (const juce::String& id, float realValue);

    APVTS apvts;
    juce::MidiKeyboardState keyboardState;
    juce::MidiMessageCollector midiCollector;

    // ---- Visualización ----
    static constexpr int scopeSize = 2048;
    std::array<float, scopeSize> scope {};
    std::atomic<int> scopePos { 0 };
    std::atomic<float> meterL { 0.0f }, meterR { 0.0f };
    std::array<std::atomic<float>, rx::numDests> modDisplay;
    std::atomic<int> activeVoices { 0 };

private:
    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void fillBlock();
    void applyEffects (juce::AudioBuffer<float>& buffer, const float* globalVal, int n);
    void reloadAssetsFromState();
    void writeAssetsToState (juce::ValueTree&) const;
    void timerCallback() override;
    void installTable (int osc, std::unique_ptr<rx::Wavetable>);
    void applyFactoryPreset (int index);

    juce::SharedResourcePointer<rx::FullWavetableBank> bank;
    juce::SharedResourcePointer<rx::SampleBank> sampleBank;
    std::atomic<bool> presetChanged { false };
    std::atomic<const rx::Wavetable*> custom[rx::numOsc] {};
    std::atomic<const rx::SampleData*> sample { nullptr };
    std::vector<std::unique_ptr<rx::SampleData>> keepSamples;   // nunca se liberan mientras vive el plugin
    juce::String samplePath;

    // tablas personalizadas: la activa, las retiradas (se liberan cuando el audio ya no las usa)
    std::unique_ptr<rx::Wavetable> liveTable[rx::numOsc];
    struct Retired { std::unique_ptr<rx::Wavetable> t; juce::uint64 block; };
    std::vector<Retired> retired;
    std::atomic<juce::uint64> blockCounter { 0 };
    std::atomic<bool> inBlock { false };
    std::atomic<int> tableVer[rx::numOsc] {}, modelGen[rx::numOsc] {};

    mutable std::mutex modelLock;   // modelos, caché base64 y tablas listas
    rx::WtModel models[rx::numOsc];
    mutable juce::String modelB64[rx::numOsc];
    mutable bool b64Valid[rx::numOsc] {};
    std::unique_ptr<rx::Wavetable> ready[rx::numOsc];
    std::mutex installLock;

    struct Renderer;
    std::unique_ptr<Renderer> renderer;
    juce::AudioFormatManager formats;

    std::array<juce::NormalisableRange<float>, rx::numDests> ranges;
    std::array<juce::RangedAudioParameter*, rx::numDests> destParams {};

    rx::Engine engine;
public:
    rx::Arp arp;
private:
    double arpFreePpq = 0.0;
    rx::Block block;
    double sr = 44100.0;

    // efectos
    juce::dsp::Compressor<float> comp;
    using EqBand = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    EqBand eqLow, eqMid, eqHigh;
    float eqCache[3] { 99, 99, 99 };
    juce::dsp::NoiseGate<float> expander;
    juce::dsp::Chorus<float> chorus, flanger;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::Reverb reverb;
    std::vector<float> delayL, delayR;
    int delayW = 0;
    float delayLpL = 0, delayLpR = 0, delaySmoothed = 0;
    float crushHoldL = 0, crushHoldR = 0;
    int crushCount = 0;
    float duckGain = 1.0f;
    double freePpq = 0.0;
    juce::SmoothedValue<float> volume;

    juce::Array<juce::File> userPresets;

    // punteros cacheados (el hilo de audio no construye strings)
    std::atomic<float>* cSlotSrc[rx::numSlots] {}; std::atomic<float>* cSlotDst[rx::numSlots] {}; std::atomic<float>* cSlotAmt[rx::numSlots] {};
    std::atomic<float>* cOscOn[rx::numOsc] {}; std::atomic<float>* cOscWt[rx::numOsc] {}; std::atomic<float>* cOscUni[rx::numOsc] {};
    std::atomic<float>* cOscDest[rx::numOsc] {}; std::atomic<float>* cOscSemi[rx::numOsc] {};
    std::atomic<float>* cFiltOn[rx::numFilters] {}; std::atomic<float>* cFiltType[rx::numFilters] {}; std::atomic<float>* cFiltKt[rx::numFilters] {};
    std::atomic<float>* cEnv[rx::numEnv][4] {};
    std::atomic<float>* cLfo[rx::numLfo][5] {};
    std::atomic<float>* cMacro[rx::numMacros] {};
    std::atomic<float>* cArp[8] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReggaeluxProcessor)
};
