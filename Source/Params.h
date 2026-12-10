#pragma once
#include "dsp/Arp.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace rx
{
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::StringArray UL (std::initializer_list<const char*> l)
{
    juce::StringArray a;
    for (auto* s : l) a.add (U (s));
    return a;
}

constexpr int numOsc = 3, numFilters = 2, numEnv = 3, numLfo = 3, numSlots = 16, numMacros = 4;
constexpr int maxVoices = 16, maxUnison = 8;

inline juce::StringArray wavetableNames()
{
    // El índice 12 (PERSONALIZADO) se mantiene fijo por compatibilidad; las tablas nuevas van después.
    return UL ({ "BÁSICO", "PULSO PWM", "VOCAL CHOP", "MARIMBA BELL", "PLUCK GLASS", "SUB 808",
                 "FM ORGÁNICO", "FM METAL", "HARD SYNC", "WAVEFOLD", "DIGITAL", "FLAUTA", "PERSONALIZADO",
                 "CUERDAS", "PIANO", "STEEL DRUM", "KALIMBA", "METALES", "CORO", "ÓRGANO", "ACORDEÓN",
                 "GUITARRA", "CAJA DE MÚSICA", "SIERRA ANALÓGICA", "CHIP 8 BIT",
                 "VOZ A-E-I-O-U", "VOZ FEMENINA", "CUATRO BORICUA", "NYLON", "TRES", "RHODES", "BRASS STAB", "SAXO",
                 "PIANO DE COLA", "ARPA", "PIZZICATO", "MARIMBA", "CAÑA", "CORO AAH", "VOZ GRAVE", "GRITO",
                 "REQUINTO", "TROMPETA", "TUBA" });
}
constexpr int customTableIndex = 12, numWavetableChoices = 44, numFactoryTables = numWavetableChoices - 1;
// índice de la elección del parámetro → índice en el banco de tablas de fábrica
constexpr int bankIndexForChoice (int choice) { return choice < customTableIndex ? choice : choice - 1; }
constexpr int choiceForBankIndex (int bank) { return bank < customTableIndex ? bank : bank + 1; }
// tablas nuevas (índices de la elección)
enum NewTable { tCuerdas = 13, tPiano, tSteel, tKalimba, tMetales, tCoro, tOrgano, tAcordeon, tGuitarra, tCajaMusica, tSierraAna, tChip };

// ---- Biblioteca de samples de fábrica (sintetizados por Reggaelux: sin muestras de terceros) ----
// El orden es fijo: el parámetro smp_type guarda 3 + índice. Añadir siempre al final.
enum FactorySample
{
    // VOCES
    S_HEY, S_OYE, S_YEAH, S_EY, S_UH, S_CHOP_AH, S_CHOP_OH, S_HOOK, S_CORO_AH, S_CORO_OO, S_VOZ_FEM, S_SUSPIRO,
    // PERCUSIÓN LATINA
    S_TIMBAL, S_TIMBAL_ALTO, S_CASCARA, S_CONGA, S_CONGA_SLAP, S_BONGO, S_TAMBORA, S_CENCERRO, S_CLAVE, S_GUIRA,
    S_MARACA, S_PALMAS, S_CAJA, S_CAJA_POUNDER, S_PLATILLO,
    // INSTRUMENTOS
    S_NYLON, S_CUATRO, S_TRES, S_ARPA, S_PIZZ, S_MARIMBA, S_STEEL, S_KALIMBA, S_PIANO, S_RHODES, S_CAMPANA,
    S_METALES, S_SAXO, S_ORQUESTA, S_FLAUTA, S_GOTA,
    // FX
    S_SIRENA, S_BOCINA, S_LASER, S_SUBIDA, S_BAJADA, S_IMPACTO, S_REVERSO, S_SCRATCH, S_SILBATO, S_RADIO,
    // TEXTURAS
    S_VINILO, S_CINTA, S_LLUVIA, S_OLAS, S_VIENTO,
    // MEXA (añadidos al final: no cambian los índices guardados)
    S_REQUINTO, S_DOCE, S_TOLOLOCHE, S_TUBA, S_TROMPETA, S_ACORDEON, S_GUIRO,
    numFactorySamples
};

struct SampleInfo { const char* category; const char* name; };
inline const SampleInfo* sampleInfo()
{
    static const SampleInfo info[numFactorySamples] = {
        { "VOCES", "HEY!" }, { "VOCES", "OYE" }, { "VOCES", "YEAH" }, { "VOCES", "EY" }, { "VOCES", "UH!" },
        { "VOCES", "CHOP AH" }, { "VOCES", "CHOP OH" }, { "VOCES", "HOOK AY-YE" }, { "VOCES", "CORO AAH" },
        { "VOCES", "CORO OOH" }, { "VOCES", "VOZ FEMENINA" }, { "VOCES", "SUSPIRO" },
        { "PERCUSIÓN LATINA", "TIMBAL" }, { "PERCUSIÓN LATINA", "TIMBAL ALTO" }, { "PERCUSIÓN LATINA", "CÁSCARA" },
        { "PERCUSIÓN LATINA", "CONGA" }, { "PERCUSIÓN LATINA", "CONGA SLAP" }, { "PERCUSIÓN LATINA", "BONGÓ" },
        { "PERCUSIÓN LATINA", "TAMBORA" }, { "PERCUSIÓN LATINA", "CENCERRO" }, { "PERCUSIÓN LATINA", "CLAVE" },
        { "PERCUSIÓN LATINA", "GÜIRA" }, { "PERCUSIÓN LATINA", "MARACA" }, { "PERCUSIÓN LATINA", "PALMAS" },
        { "PERCUSIÓN LATINA", "CAJA REGGAETÓN" }, { "PERCUSIÓN LATINA", "CAJA POUNDER" }, { "PERCUSIÓN LATINA", "PLATILLO" },
        { "INSTRUMENTOS", "GUITARRA NYLON" }, { "INSTRUMENTOS", "CUATRO" }, { "INSTRUMENTOS", "TRES CUBANO" },
        { "INSTRUMENTOS", "ARPA" }, { "INSTRUMENTOS", "PIZZICATO" }, { "INSTRUMENTOS", "MARIMBA" },
        { "INSTRUMENTOS", "STEEL DRUM" }, { "INSTRUMENTOS", "KALIMBA" }, { "INSTRUMENTOS", "PIANO" },
        { "INSTRUMENTOS", "RHODES" }, { "INSTRUMENTOS", "CAMPANA" }, { "INSTRUMENTOS", "METALES STAB" },
        { "INSTRUMENTOS", "SAXO" }, { "INSTRUMENTOS", "ORQUESTA HIT" }, { "INSTRUMENTOS", "FLAUTA DE CAÑA" },
        { "INSTRUMENTOS", "GOTA" },
        { "FX", "SIRENA" }, { "FX", "BOCINA" }, { "FX", "LÁSER" }, { "FX", "SUBIDA" }, { "FX", "BAJADA" },
        { "FX", "IMPACTO" }, { "FX", "PLATILLO REVERSO" }, { "FX", "SCRATCH" }, { "FX", "SILBATO" }, { "FX", "RADIO" },
        { "TEXTURAS", "VINILO" }, { "TEXTURAS", "CINTA" }, { "TEXTURAS", "LLUVIA" }, { "TEXTURAS", "OLAS" },
        { "TEXTURAS", "VIENTO" },
        { "MEXA", "REQUINTO" }, { "MEXA", "DOCE CUERDAS" }, { "MEXA", "TOLOLOCHE" }, { "MEXA", "TUBA" },
        { "MEXA", "TROMPETA MARIACHI" }, { "MEXA", "ACORDEÓN NORTEÑO" }, { "MEXA", "GÜIRO" } };
    return info;
}
constexpr int firstFactorySampleChoice = 3;   // 0 ruido blanco, 1 ruido rosa, 2 archivo
inline juce::StringArray samplerSourceNames()
{
    auto a = UL ({ "RUIDO BLANCO", "RUIDO ROSA", "MUESTRA (ARCHIVO)" });
    for (int i = 0; i < numFactorySamples; ++i) a.add (U (sampleInfo()[i].name));
    return a;
}

inline juce::StringArray routeNames()      { return UL ({ "→ FILTRO 1", "→ FILTRO 2", "→ F1 + F2", "→ DIRECTO" }); }
inline juce::StringArray filterTypeNames() { return UL ({ "LADDER LP24", "LADDER LP12", "SVF LP12", "SVF LP24", "SVF HP12", "SVF BP12", "SVF NOTCH", "COMB" }); }
inline juce::StringArray lfoShapeNames()   { return UL ({ "SENO", "TRIÁNGULO", "RAMPA SUBE", "RAMPA BAJA", "CUADRADA", "S&H", "ALEATORIO SUAVE" }); }
inline juce::StringArray lfoSyncNames()
{
    return UL ({ "LIBRE (HZ)", "4 COMPASES", "2 COMPASES", "1 COMPÁS", "1/2", "1/4", "1/8", "1/16", "1/32",
                 "1/4 T", "1/8 T", "1/16 T", "1/4 .", "1/8 ." });
}
inline double lfoSyncBeats (int i)
{
    static const double b[] = { 0, 16, 8, 4, 2, 1, 0.5, 0.25, 0.125, 2.0 / 3, 1.0 / 3, 1.0 / 6, 1.5, 0.75 };
    return b[juce::jlimit (0, 13, i)];
}

enum Src { sNone = 0, sEnv1, sEnv2, sEnv3, sLfo1, sLfo2, sLfo3, sVel, sNote, sRand, sPress, sModW,
           sMacro1, sMacro2, sMacro3, sMacro4, numSrc };
inline juce::StringArray sourceNames()
{
    return UL ({ "—", "ENV 1", "ENV 2", "ENV 3", "LFO 1", "LFO 2", "LFO 3", "VELOCIDAD", "NOTA", "ALEATORIO",
                 "PRESIÓN", "MOD WHEEL", "M1 BRILLO", "M2 ESPACIO", "M3 SUCIO", "M4 MOVIMIENTO" });
}

// ---- Destinos de modulación ----
enum OscK  { kPos, kLvl, kPan, kSemi, kFine, kDet, kSpr, numOscK };
enum FiltK { kCut, kRes, kDrv, kMix, numFiltK };
constexpr int oscDest (int o, int k)  { return o * numOscK + k; }
constexpr int dSmpLvl = numOsc * numOscK, dSmpPan = dSmpLvl + 1;
constexpr int filtDest (int f, int k) { return dSmpPan + 1 + f * numFiltK + k; }
constexpr int lfoRateDest (int l)     { return filtDest (numFilters, 0) + l; }
constexpr int numVoiceDests = lfoRateDest (numLfo);
enum GlobalDest { gVolume = numVoiceDests, gDistDrive, gDistMix, gCompThr, gEqLow, gEqHigh, gChoMix, gFlaMix,
                  gPhaMix, gDlyMix, gDlyFb, gRevMix, gRevSize, gDemAmt, numDests };

struct DestInfo { juce::String id, name; };

inline const std::vector<DestInfo>& dests()
{
    static const std::vector<DestInfo> d = []
    {
        std::vector<DestInfo> v;
        const char* ok[] = { "pos", "lvl", "pan", "semi", "fine", "det", "spr" };
        const char* on[] = { "POSICIÓN WT", "NIVEL", "PAN", "TONO", "FINO", "DETUNE", "SPREAD" };
        for (int o = 0; o < numOsc; ++o)
            for (int k = 0; k < numOscK; ++k)
                v.push_back ({ "o" + juce::String (o + 1) + "_" + ok[k], "OSC" + juce::String (o + 1) + " " + U (on[k]) });
        v.push_back ({ "smp_lvl", "SAMPLER NIVEL" });
        v.push_back ({ "smp_pan", "SAMPLER PAN" });
        const char* fk[] = { "cut", "res", "drv", "mix" };
        const char* fn[] = { "CUTOFF", "RES", "DRIVE", "MIX" };
        for (int f = 0; f < numFilters; ++f)
            for (int k = 0; k < numFiltK; ++k)
                v.push_back ({ "f" + juce::String (f + 1) + "_" + fk[k], "F" + juce::String (f + 1) + " " + fn[k] });
        for (int l = 0; l < numLfo; ++l)
            v.push_back ({ "l" + juce::String (l + 1) + "_rate", "LFO" + juce::String (l + 1) + " RATE" });
        v.push_back ({ "volume", "VOLUMEN" });
        v.push_back ({ "dist_drive", "DIST DRIVE" });
        v.push_back ({ "dist_mix", "DIST MIX" });
        v.push_back ({ "comp_thr", "COMP UMBRAL" });
        v.push_back ({ "eq_low", "EQ GRAVES" });
        v.push_back ({ "eq_high", "EQ AGUDOS" });
        v.push_back ({ "cho_mix", "CHORUS MIX" });
        v.push_back ({ "fla_mix", "FLANGER MIX" });
        v.push_back ({ "pha_mix", "PHASER MIX" });
        v.push_back ({ "dly_mix", "DELAY MIX" });
        v.push_back ({ "dly_fb", "DELAY FEEDBACK" });
        v.push_back ({ "rev_mix", "REVERB MIX" });
        v.push_back ({ "rev_size", U ("REVERB TAMAÑO") });
        v.push_back ({ "dem_amt", "DEMBOW" });
        jassert ((int) v.size() == numDests);
        return v;
    }();
    return d;
}

inline int destIndexForParam (const juce::String& id)
{
    const auto& d = dests();
    for (int i = 0; i < (int) d.size(); ++i)
        if (d[(size_t) i].id == id) return i;
    return -1;
}

inline juce::StringArray destNames()
{
    juce::StringArray a { U ("—") };
    for (auto& d : dests()) a.add (d.name);
    return a;
}

inline juce::String slotId (int slot, const char* what) { return "m" + juce::String (slot + 1) + "_" + what; }

// ---- Layout de parámetros ----
inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using F = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    using B = juce::AudioParameterBool;
    using I = juce::AudioParameterInt;
    using R = juce::NormalisableRange<float>;

    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pid  = [] (const juce::String& id) { return juce::ParameterID { id, 1 }; };
    auto skew = [] (float lo, float hi, float c) { R r (lo, hi); r.setSkewForCentre (c); return r; };
    auto addF = [&] (const juce::String& id, const juce::String& n, R r, float def) { l.add (std::make_unique<F> (pid (id), n, r, def)); };
    auto addC = [&] (const juce::String& id, const juce::String& n, const juce::StringArray& c, int def) { l.add (std::make_unique<C> (pid (id), n, c, def)); };
    auto addB = [&] (const juce::String& id, const juce::String& n, bool def) { l.add (std::make_unique<B> (pid (id), n, def)); };
    auto addI = [&] (const juce::String& id, const juce::String& n, int lo, int hi, int def) { l.add (std::make_unique<I> (pid (id), n, lo, hi, def)); };

    for (int o = 0; o < numOsc; ++o)
    {
        const auto p = "o" + juce::String (o + 1) + "_";
        const auto n = "OSC" + juce::String (o + 1) + " ";
        addB (p + "on",   n + "On", o == 0);
        addC (p + "wt",   n + "Wavetable", wavetableNames(), 0);
        addF (p + "pos",  n + U ("Posición"), R (0, 1), 0.0f);
        addF (p + "lvl",  n + "Nivel", R (0, 1), 0.7f);
        addF (p + "pan",  n + "Pan", R (-1, 1), 0.0f);
        addF (p + "semi", n + "Tono", R (-48, 48, 1), 0.0f);
        addF (p + "fine", n + "Fino", R (-100, 100), 0.0f);
        addI (p + "uni",  n + "Unison", 1, maxUnison, 1);
        addF (p + "det",  n + "Detune", R (0, 1), 0.25f);
        addF (p + "spr",  n + "Spread", R (0, 1), 0.7f);
        addC (p + "dest", n + "Destino", routeNames(), 0);
    }

    addB ("smp_on", "Sampler On", false);
    addC ("smp_type", "Sampler Fuente", samplerSourceNames(), 0);
    addF ("smp_lvl", "Sampler Nivel", R (0, 1), 0.5f);
    addF ("smp_pan", "Sampler Pan", R (-1, 1), 0.0f);
    addB ("smp_loop", "Sampler Loop", true);
    addC ("smp_dest", "Sampler Destino", routeNames(), 0);
    addF ("smp_tune", "Sampler Tono", R (-24, 24, 1), 0.0f);
    addF ("smp_start", "Sampler Inicio", R (0, 0.9f), 0.0f);
    addB ("smp_key", "Sampler Sigue Teclado", true);
    addB ("smp_1shot", "Sampler One-Shot", false);

    for (int f = 0; f < numFilters; ++f)
    {
        const auto p = "f" + juce::String (f + 1) + "_";
        const auto n = "Filtro " + juce::String (f + 1) + " ";
        addB (p + "on",   n + "On", f == 0);
        addC (p + "type", n + "Tipo", filterTypeNames(), f == 0 ? 0 : 5);
        addF (p + "cut",  n + "Cutoff", skew (20.0f, 20000.0f, 1000.0f), f == 0 ? 8000.0f : 1500.0f);
        addF (p + "res",  n + "Res", R (0, 1), 0.15f);
        addF (p + "drv",  n + "Drive", R (0, 1), 0.0f);
        addF (p + "mix",  n + "Mix", R (0, 1), 1.0f);
        addF (p + "kt",   n + "Keytrack", R (0, 1), 0.0f);
    }
    addC ("f_route", "Ruteo Filtros", UL ({ "PARALELO", "SERIE" }), 0);

    const float envDef[3][4] = { { 0.003f, 0.4f, 0.8f, 0.25f }, { 0.003f, 0.35f, 0.0f, 0.3f }, { 0.001f, 0.12f, 0.0f, 0.12f } };
    for (int e = 0; e < numEnv; ++e)
    {
        const auto p = "e" + juce::String (e + 1) + "_";
        const auto n = "Env " + juce::String (e + 1) + " ";
        addF (p + "a", n + "Attack",  skew (0.0005f, 10.0f, 0.3f), envDef[e][0]);
        addF (p + "d", n + "Decay",   skew (0.001f, 10.0f, 0.6f),  envDef[e][1]);
        addF (p + "s", n + "Sustain", R (0, 1), envDef[e][2]);
        addF (p + "r", n + "Release", skew (0.001f, 10.0f, 0.6f),  envDef[e][3]);
    }

    for (int i = 0; i < numLfo; ++i)
    {
        const auto p = "l" + juce::String (i + 1) + "_";
        const auto n = "LFO " + juce::String (i + 1) + " ";
        addC (p + "shape",  n + "Forma", lfoShapeNames(), 0);
        addF (p + "rate",   n + "Rate", skew (0.01f, 30.0f, 2.0f), 2.0f);
        addC (p + "sync",   n + "Sync", lfoSyncNames(), 0);
        addF (p + "smooth", n + "Smooth", R (0, 1), 0.0f);
        addF (p + "delay",  n + "Delay", skew (0.0f, 4.0f, 0.5f), 0.0f);
        addC (p + "mode",   n + "Modo", UL ({ "RETRIGGER", "LIBRE" }), 0);
    }

    for (int s = 0; s < numSlots; ++s)
    {
        const auto n = "Mod " + juce::String (s + 1) + " ";
        addC (slotId (s, "src"), n + "Fuente", sourceNames(), 0);
        addC (slotId (s, "dst"), n + "Destino", destNames(), 0);
        addF (slotId (s, "amt"), n + "Cantidad", R (-1, 1), 0.0f);
    }

    for (int m = 0; m < numMacros; ++m)
        addF ("macro" + juce::String (m + 1), "Macro " + juce::String (m + 1), R (0, 1), 0.0f);

    addI ("voices", "Voces", 1, maxVoices, 8);
    addF ("glide", "Glide", skew (0.0f, 2.0f, 0.3f), 0.0f);
    addB ("legato", "Legato", false);

    // ---- Arpegiador ----
    addB ("arp_on", "Arp On", false);
    addB ("arp_latch", "Arp Latch", false);
    addC ("arp_mode", "Arp Modo", arpModeNames(), 0);
    addC ("arp_rate", "Arp Velocidad", arpRateNames(), 3);
    addI ("arp_oct", "Arp Octavas", 1, 4, 1);
    addF ("arp_gate", "Arp Gate", R (0.05f, 1.0f), 0.6f);
    addF ("arp_swing", "Arp Swing", R (0.0f, 0.5f), 0.0f);
    addC ("arp_rhythm", "Arp Ritmo", arpRhythmNames(), 0);
    addI ("bend", "Pitch Bend", 1, 24, 2);
    addF ("velsens", "Sensibilidad Velocidad", R (0, 1), 0.7f);
    addF ("volume", "Volumen", R (-36.0f, 6.0f), -6.0f);

    // ---- Efectos ----
    addB ("dist_on", "Dist On", false);
    addF ("dist_drive", "Dist Drive", R (0, 1), 0.3f);
    addC ("dist_type", "Dist Tipo", UL ({ "SUAVE", "DURO", "FOLD", "BITCRUSH" }), 0);
    addF ("dist_mix", "Dist Mix", R (0, 1), 1.0f);

    addB ("comp_on", "Comp On", false);
    addF ("comp_thr", "Comp Umbral", R (-40.0f, 0.0f), -18.0f);
    addF ("comp_ratio", "Comp Ratio", skew (1.0f, 20.0f, 4.0f), 4.0f);
    addF ("comp_gain", "Comp Ganancia", R (0.0f, 24.0f), 6.0f);

    addB ("eq_on", "EQ On", false);
    addF ("eq_low", "EQ Graves", R (-15.0f, 15.0f), 0.0f);
    addF ("eq_mid", "EQ Medios", R (-15.0f, 15.0f), 0.0f);
    addF ("eq_high", "EQ Agudos", R (-15.0f, 15.0f), 0.0f);

    addB ("exp_on", "Expander On", false);
    addF ("exp_thr", "Expander Umbral", R (-70.0f, 0.0f), -35.0f);
    addF ("exp_ratio", "Expander Ratio", skew (1.0f, 10.0f, 3.0f), 3.0f);

    addB ("cho_on", "Chorus On", false);
    addF ("cho_mix", "Chorus Mix", R (0, 1), 0.4f);
    addF ("cho_rate", "Chorus Rate", R (0, 1), 0.3f);
    addF ("cho_depth", "Chorus Depth", R (0, 1), 0.4f);

    addB ("fla_on", "Flanger On", false);
    addF ("fla_mix", "Flanger Mix", R (0, 1), 0.4f);
    addF ("fla_rate", "Flanger Rate", R (0, 1), 0.25f);
    addF ("fla_fb", "Flanger Feedback", R (0.0f, 0.95f), 0.6f);

    addB ("pha_on", "Phaser On", false);
    addF ("pha_mix", "Phaser Mix", R (0, 1), 0.5f);
    addF ("pha_rate", "Phaser Rate", R (0, 1), 0.25f);
    addF ("pha_fb", "Phaser Feedback", R (0.0f, 0.9f), 0.5f);

    addB ("dly_on", "Delay On", false);
    addF ("dly_mix", "Delay Mix", R (0, 1), 0.25f);
    addF ("dly_fb", "Delay Feedback", R (0.0f, 0.9f), 0.4f);
    addC ("dly_time", "Delay Tiempo", UL ({ "1/4", "1/8", "1/8 .", "1/16", "1/4 T", "1/8 T" }), 2);

    addB ("rev_on", "Reverb On", true);
    addF ("rev_mix", "Reverb Mix", R (0, 1), 0.15f);
    addF ("rev_size", U ("Reverb Tamaño"), R (0, 1), 0.5f);
    addF ("rev_damp", "Reverb Damping", R (0, 1), 0.45f);

    addB ("dem_on", "Dembow On", false);
    addF ("dem_amt", "Dembow", R (0, 1), 0.5f);
    return l;
}
} // namespace rx
