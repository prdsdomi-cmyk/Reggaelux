// Banco de fábrica de Reggaelux.
// Todos los sonidos se programan aquí con un pequeño lenguaje (struct P) sobre los parámetros.
// Convención de macros en todo el banco:  M1 BRILLO · M2 ESPACIO · M3 SUCIO · M4 MOVIMIENTO (dembow).
#include "FactoryPresets.h"
#include "PluginProcessor.h"

namespace rx
{
void PresetBuilder::set (const juce::String& id, float v) { p.setParam (id, v); }

void PresetBuilder::mod (int src, const char* dst, float amt)
{
    if (slot >= numSlots) return;
    set (slotId (slot, "src"), (float) src);
    set (slotId (slot, "dst"), (float) (destIndexForParam (dst) + 1));
    set (slotId (slot, "amt"), amt);
    ++slot;
}

namespace
{
// ---- constantes legibles ----
// posiciones de la tabla BÁSICO
constexpr float SIN = 0.0f, TRI = 0.333f, SAW = 0.667f, SQR = 1.0f;
// tablas
enum { BASICO = 0, PWM, VOCAL, MARIMBA, GLASS, SUB808, FMORG, FMMET, SYNC, FOLD, DIGI, FLAUTA,
       CUERDAS = tCuerdas, PIANO, STEEL, KALIMBA, METALES, CORO, ORGANO, ACORDEON, GUITARRA, CAJA, SIERRA, CHIP,
       VOZAEIOU, VOZFEM, CUATROWT, NYLONWT, TRESWT, RHODESWT, BRASSWT, SAXOWT,
       PIANOWT, ARPAWT, PIZZWT, MARIMBAWT, CANAWT, COROWT, VOZGRAVE, GRITOWT,
       REQUINTOWT, TROMPETAWT, TUBAWT };
// filtros
enum { LP24 = 0, LP12, SLP12, SLP24, HP, BP, NOTCH, COMB };
// rutas
enum { F1 = 0, F2, F12, DIRECTO };
// LFO
enum { L_SIN = 0, L_TRI, L_UP, L_DOWN, L_SQR, L_SH, L_SMOOTH };
enum { S_HZ = 0, S_4BAR, S_2BAR, S_1BAR, S_2, S_4, S_8, S_16, S_32, S_4T, S_8T, S_16T, S_4D, S_8D };
// delay
enum { D_4 = 0, D_8, D_8D, D_16, D_4T, D_8T };
// distorsión
enum { SUAVE = 0, DURO, PLIEGUE, CRUSH };

inline float st (float semis) { return semis / 96.0f; }     // cantidad de modulación para TONO
inline float ct (float cents) { return cents / 200.0f; }    // cantidad de modulación para FINO

struct P
{
    PresetBuilder& b;
    bool standardMacros = true;

    static juce::String o (int n, const char* k) { return "o" + juce::String (n) + "_" + k; }
    float get (const char* id) const { return b.p.apvts.getRawParameterValue (id)->load(); }

    P& osc (int n, int wt, float pos, float lvl = 0.7f)
    {
        b.set (o (n, "on"), 1); b.set (o (n, "wt"), (float) wt); b.set (o (n, "pos"), pos); b.set (o (n, "lvl"), lvl);
        return *this;
    }
    P& off (int n)                                   { b.set (o (n, "on"), 0); return *this; }
    P& uni (int n, int v, float det, float spr = 0.7f){ b.set (o (n, "uni"), (float) v); b.set (o (n, "det"), det); b.set (o (n, "spr"), spr); return *this; }
    P& tune (int n, float semi, float fine = 0.0f)   { b.set (o (n, "semi"), semi); b.set (o (n, "fine"), fine); return *this; }
    P& pan (int n, float v)                          { b.set (o (n, "pan"), v); return *this; }
    P& to (int n, int dest)                          { b.set (o (n, "dest"), (float) dest); return *this; }
    P& noise (float lvl, int type = 0, int dest = F1)
    {
        b.set ("smp_on", 1); b.set ("smp_type", (float) type); b.set ("smp_lvl", lvl); b.set ("smp_dest", (float) dest);
        return *this;
    }
    // sampler con un sonido de la biblioteca de fábrica (S_*)
    P& sample (int id, float lvl = 0.8f, int dest = F1, bool key = true, bool loop = false, float tune = 0.0f, float start = 0.0f)
    {
        b.set ("smp_on", 1); b.set ("smp_type", (float) (firstFactorySampleChoice + id)); b.set ("smp_lvl", lvl);
        b.set ("smp_dest", (float) dest); b.set ("smp_key", key ? 1.0f : 0.0f); b.set ("smp_loop", loop ? 1.0f : 0.0f);
        b.set ("smp_tune", tune); b.set ("smp_start", start);
        return *this;
    }
    // golpe suelto: solo el sample, sigue el teclado (Do4 = tono original) y suena entero
    P& hit (int id, float lvl = 0.85f, float rel = 0.8f, float tune = 0.0f)
    {
        off (1); sample (id, lvl, F1, true, false, tune); f1 (LP24, 19000, 0.0f); b.set ("smp_1shot", 1);
        return amp (0.0005f, 0.01f, 1.0f, rel);
    }
    P& filt (int n, int type, float cut, float res = 0.15f, float drv = 0.0f, float kt = 0.0f)
    {
        const auto f = "f" + juce::String (n) + "_";
        b.set (f + "on", 1); b.set (f + "type", (float) type); b.set (f + "cut", cut); b.set (f + "res", res);
        b.set (f + "drv", drv); b.set (f + "kt", kt);
        return *this;
    }
    P& f1 (int type, float cut, float res = 0.15f, float drv = 0.0f, float kt = 0.0f) { return filt (1, type, cut, res, drv, kt); }
    P& f2 (int type, float cut, float res = 0.15f, float drv = 0.0f, float kt = 0.0f) { return filt (2, type, cut, res, drv, kt); }
    P& f1off()                                       { b.set ("f1_on", 0); return *this; }
    P& serie()                                       { b.set ("f_route", 1); return *this; }
    P& env (int n, float a, float d, float s, float r)
    {
        const auto e = "e" + juce::String (n) + "_";
        b.set (e + "a", a); b.set (e + "d", d); b.set (e + "s", s); b.set (e + "r", r);
        return *this;
    }
    P& amp (float a, float d, float s, float r)      { return env (1, a, d, s, r); }
    P& lfo (int n, int shape, float hz, float smooth = 0.0f, float delay = 0.0f, bool free = false)
    {
        const auto l = "l" + juce::String (n) + "_";
        b.set (l + "shape", (float) shape); b.set (l + "sync", 0); b.set (l + "rate", hz);
        b.set (l + "smooth", smooth); b.set (l + "delay", delay); b.set (l + "mode", free ? 1.0f : 0.0f);
        return *this;
    }
    P& lfoSync (int n, int shape, int sync, bool free = true, float smooth = 0.0f)
    {
        const auto l = "l" + juce::String (n) + "_";
        b.set (l + "shape", (float) shape); b.set (l + "sync", (float) sync);
        b.set (l + "smooth", smooth); b.set (l + "mode", free ? 1.0f : 0.0f);
        return *this;
    }
    P& mono (float glide = 0.0f, bool legato = false) { b.set ("voices", 1); b.set ("glide", glide); b.set ("legato", legato ? 1.0f : 0.0f); return *this; }
    P& poly (int v)                                  { b.set ("voices", (float) v); return *this; }
    P& vel (float sens)                              { b.set ("velsens", sens); return *this; }
    P& bend (int semis)                              { b.set ("bend", (float) semis); return *this; }
    P& m (int src, const char* dst, float amt)       { b.mod (src, dst, amt); return *this; }

    P& dist (int type, float drive, float mix = 1.0f) { b.set ("dist_on", 1); b.set ("dist_type", (float) type); b.set ("dist_drive", drive); b.set ("dist_mix", mix); return *this; }
    P& comp (float thr = -18.0f, float ratio = 4.0f, float gain = 6.0f) { b.set ("comp_on", 1); b.set ("comp_thr", thr); b.set ("comp_ratio", ratio); b.set ("comp_gain", gain); return *this; }
    P& eq (float lo, float mid, float hi)            { b.set ("eq_on", 1); b.set ("eq_low", lo); b.set ("eq_mid", mid); b.set ("eq_high", hi); return *this; }
    P& expander (float thr, float ratio)             { b.set ("exp_on", 1); b.set ("exp_thr", thr); b.set ("exp_ratio", ratio); return *this; }
    P& cho (float mix, float rate = 0.3f, float depth = 0.4f) { b.set ("cho_on", 1); b.set ("cho_mix", mix); b.set ("cho_rate", rate); b.set ("cho_depth", depth); return *this; }
    P& fla (float mix, float rate = 0.25f, float fb = 0.6f)   { b.set ("fla_on", 1); b.set ("fla_mix", mix); b.set ("fla_rate", rate); b.set ("fla_fb", fb); return *this; }
    P& pha (float mix, float rate = 0.25f, float fb = 0.5f)   { b.set ("pha_on", 1); b.set ("pha_mix", mix); b.set ("pha_rate", rate); b.set ("pha_fb", fb); return *this; }
    P& dly (int time, float mix, float fb = 0.35f)   { b.set ("dly_on", 1); b.set ("dly_time", (float) time); b.set ("dly_mix", mix); b.set ("dly_fb", fb); return *this; }
    P& rev (float mix, float size = 0.5f, float damp = 0.45f)
    {
        if (mix <= 0.0f) { b.set ("rev_on", 0); return *this; }
        b.set ("rev_on", 1); b.set ("rev_mix", mix); b.set ("rev_size", size); b.set ("rev_damp", damp);
        return *this;
    }
    P& dem (float amt)                               { b.set ("dem_on", 1); b.set ("dem_amt", amt); return *this; }
    P& noStd()                                       { standardMacros = false; return *this; }
    // arpegiador: modo (A_*), velocidad (R_*), octavas, gate, ritmo (RY_*), swing
    P& arp (int mode, int rate, int oct = 1, float gate = 0.6f, int rhythm = 0, float swing = 0.0f)
    {
        b.set ("arp_on", 1); b.set ("arp_mode", (float) mode); b.set ("arp_rate", (float) rate); b.set ("arp_oct", (float) oct);
        b.set ("arp_gate", gate); b.set ("arp_rhythm", (float) rhythm); b.set ("arp_swing", swing);
        return *this;
    }

    // Macros estándar del banco (se aplican al final de cada preset)
    void finish()
    {
        if (! standardMacros) return;
        m (sMacro1, "f1_cut", 0.28f);
        if (get ("f2_on") > 0.5f) m (sMacro1, "f2_cut", 0.22f);
        if (get ("rev_on") < 0.5f) { b.set ("rev_on", 1); b.set ("rev_mix", 0.0f); }
        m (sMacro2, "rev_mix", 0.4f);
        if (get ("dly_on") < 0.5f) { b.set ("dly_on", 1); b.set ("dly_mix", 0.0f); b.set ("dly_time", (float) D_8D); }
        m (sMacro2, "dly_mix", 0.3f);
        if (get ("dist_on") < 0.5f) { dist (SUAVE, 0.45f, 0.0f); m (sMacro3, "dist_mix", 0.85f); }
        m (sMacro3, "dist_drive", 0.4f);
        if (get ("dem_on") < 0.5f) dem (0.0f);
        m (sMacro4, "dem_amt", 0.7f);
    }
};

using Fn = std::function<void (P&)>;
FactoryPreset mk (const char* cat, const char* name, Fn f)
{
    return { cat, name, [f] (PresetBuilder& b) { P p { b }; f (p); p.finish(); } };
}

// categorías
const char* const C808   = "808 Y BAJOS";
const char* const CPLK   = "PLUCKS";
const char* const CMAL   = "CAMPANAS Y MALLETS";
const char* const CLEAD  = "LEADS";
const char* const CFLA   = "FLAUTAS Y VIENTOS";
const char* const CBRS   = "METALES Y STABS";
const char* const CSTR   = "CUERDAS";
const char* const CKEY   = "TECLAS";
const char* const CGTR   = "GUITARRAS";
const char* const CPAD   = "PADS Y ATMÓSFERAS";
const char* const CVOX   = "VOCES Y COROS";
const char* const CARP   = "ARPS Y SECUENCIAS";
enum { A_UP, A_DOWN, A_UPDOWN, A_RAND, A_ORDEN, A_ACORDE };
enum { R_4, R_8, R_8T, R_16, R_16T, R_32 };
enum { RY_RECTO, RY_TRESILLO, RY_DEMBOW, RY_CONTRA };
const char* const CFX    = "FX Y TRANSICIONES";
const char* const CPERC  = "PERCUSIÓN";
const char* const CICON  = "ICÓNICOS";
const char* const CCHOP  = "CHOPS VOCALES";
const char* const CLAT   = "PERCUSIÓN LATINA";
const char* const CINST  = "INSTRUMENTOS LATINOS";
const char* const CTEX   = "TEXTURAS Y LO-FI";
const char* const CMEXA  = "REGGAETÓN MEXA";
const char* const CREG   = "CORRIDOS Y REGIONAL";
const char* const CEXP   = "SONIDOS FRESCOS";
const char* const CGLI   = "GLITCH Y MOVIMIENTO";
const char* const CHIB   = "HÍBRIDOS DE SAMPLES";
constexpr int PK_DUMMY = -1;   // "sin filtro especial": solo saturación

std::vector<FactoryPreset> buildBank()
{
    std::vector<FactoryPreset> v;
    auto add = [&v] (const char* c, const char* n, Fn f) { v.push_back (mk (c, n, std::move (f))); };

    // =====================================================================================
    // 808 Y BAJOS — la base: sigue al bombo y a la fundamental del acorde
    // =====================================================================================
    add (C808, "808 CLÁSICO LIMPIO", [] (P& p) {
        p.osc (1, SUB808, 0.15f, 0.85f).mono (0.08f).f1 (LP24, 1800, 0.05f)
         .amp (0.001f, 1.6f, 0.0f, 0.25f).env (3, 0.001f, 0.06f, 0.0f, 0.06f).m (sEnv3, "o1_semi", st (7)).rev (0);
    });
    add (C808, "808 GLIDE MEDELLÍN", [] (P& p) {
        p.osc (1, SUB808, 0.3f, 0.85f).mono (0.12f, true).f1 (LP24, 2400, 0.08f)
         .amp (0.001f, 2.5f, 0.6f, 0.3f).env (3, 0.001f, 0.05f, 0.0f, 0.05f).m (sEnv3, "o1_semi", st (5))
         .dist (SUAVE, 0.2f, 0.6f).rev (0);
    });
    add (C808, "808 DISTORSIONADO", [] (P& p) {
        p.osc (1, SUB808, 0.6f, 0.8f).mono (0.1f).f1 (LP24, 3500, 0.1f, 0.3f)
         .amp (0.001f, 1.8f, 0.4f, 0.25f).env (3, 0.001f, 0.08f, 0.0f, 0.08f).m (sEnv3, "o1_semi", st (9))
         .dist (DURO, 0.55f, 0.85f).eq (2, 3, -2).rev (0);
    });
    add (C808, "808 CORTO PUNCH", [] (P& p) {
        p.osc (1, SUB808, 0.25f, 0.9f).mono().f1 (LP24, 2200, 0.05f)
         .amp (0.001f, 0.45f, 0.0f, 0.12f).env (3, 0.001f, 0.04f, 0.0f, 0.04f).m (sEnv3, "o1_semi", st (12))
         .comp (-20, 6, 6).rev (0);
    });
    add (C808, "808 DEMBOW DOMINICANO", [] (P& p) {
        p.osc (1, SUB808, 0.85f, 0.75f).osc (2, BASICO, SQR, 0.25f).tune (2, 12).mono (0.05f)
         .f1 (LP24, 2800, 0.2f, 0.4f).amp (0.001f, 0.9f, 0.3f, 0.15f)
         .env (3, 0.001f, 0.05f, 0.0f, 0.05f).m (sEnv3, "o1_semi", st (10)).m (sEnv3, "o2_semi", st (10))
         .dist (DURO, 0.7f, 0.9f).rev (0);
    });
    add (C808, "808 RKT TURRO", [] (P& p) {
        p.osc (1, SUB808, 0.7f, 0.8f).mono (0.15f).f1 (LP12, 1500, 0.3f, 0.5f)
         .amp (0.001f, 1.2f, 0.5f, 0.2f).env (3, 0.001f, 0.1f, 0.0f, 0.1f).m (sEnv3, "o1_semi", st (12))
         .dist (PLIEGUE, 0.4f, 0.7f).rev (0);
    });
    add (C808, "SUB SENO PURO", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.9f).mono (0.05f).f1off().amp (0.003f, 0.5f, 1.0f, 0.12f).rev (0);
    });
    add (C808, "SUB 2004 UNDERGROUND", [] (P& p) {
        p.osc (1, BASICO, 0.12f, 0.85f).mono (0.03f).f1 (LP24, 400, 0.1f)
         .amp (0.002f, 0.6f, 0.75f, 0.15f).dist (SUAVE, 0.2f, 0.5f).rev (0);
    });
    add (C808, "BAJO OCTAVAS PLAYA", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.7f).osc (2, BASICO, SIN, 0.6f).tune (2, -12).to (2, DIRECTO).mono (0.02f)
         .f1 (LP24, 900, 0.2f).amp (0.002f, 0.35f, 0.5f, 0.12f).env (2, 0.001f, 0.2f, 0.0f, 0.1f)
         .m (sEnv2, "f1_cut", 0.25f).rev (0);
    });
    add (C808, "REESE CALLEJERO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.6f).uni (1, 4, 0.3f, 0.6f).osc (2, BASICO, SAW, 0.5f).tune (2, 0, 9).uni (2, 2, 0.2f)
         .osc (3, BASICO, SIN, 0.6f).tune (3, -12).to (3, DIRECTO).mono (0.15f)
         .f1 (LP24, 650, 0.3f, 0.2f).lfo (1, L_SIN, 0.25f).m (sLfo1, "f1_cut", 0.08f)
         .dist (SUAVE, 0.3f, 0.6f).rev (0);
    });
    add (C808, "REESE OSCURO TAINY", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.6f).uni (1, 6, 0.35f, 0.8f).osc (3, BASICO, SIN, 0.7f).tune (3, -12).to (3, DIRECTO)
         .mono (0.2f, true).f1 (LP24, 420, 0.35f, 0.3f).lfo (1, L_SMOOTH, 0.4f, 0.5f).m (sLfo1, "o1_det", 0.15f)
         .pha (0.3f, 0.1f, 0.4f).rev (0.08f, 0.6f);
    });
    add (C808, "WOBBLE 1/8", [] (P& p) {
        p.osc (1, FMMET, 0.5f, 0.6f).osc (2, BASICO, SIN, 0.55f).tune (2, -12).to (2, DIRECTO).mono()
         .f1 (LP24, 500, 0.5f, 0.2f).lfoSync (1, L_SIN, S_8).m (sLfo1, "f1_cut", 0.35f).m (sLfo1, "o1_pos", 0.25f)
         .dist (PLIEGUE, 0.35f, 0.6f).rev (0);
    });
    add (C808, "WOBBLE TRESILLO", [] (P& p) {
        p.osc (1, SYNC, 0.4f, 0.6f).osc (2, BASICO, SIN, 0.55f).tune (2, -12).to (2, DIRECTO).mono()
         .f1 (LP24, 450, 0.55f).lfoSync (1, L_TRI, S_8D).m (sLfo1, "f1_cut", 0.38f).m (sLfo1, "o1_pos", 0.3f)
         .dist (DURO, 0.3f, 0.5f).rev (0);
    });
    add (C808, "BAJO PLUCK MOOG", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.6f).osc (2, BASICO, SQR, 0.4f).tune (2, -12).mono (0.04f)
         .f1 (LP24, 300, 0.45f, 0.3f).amp (0.001f, 0.4f, 0.3f, 0.1f).env (2, 0.001f, 0.25f, 0.0f, 0.1f)
         .m (sEnv2, "f1_cut", 0.4f).m (sVel, "f1_cut", 0.1f).rev (0);
    });
    add (C808, "BAJO FM GOMA", [] (P& p) {
        p.osc (1, FMORG, 0.2f, 0.75f).mono (0.06f).f1 (LP24, 1400, 0.2f)
         .env (2, 0.001f, 0.3f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.5f).amp (0.001f, 0.5f, 0.6f, 0.15f).rev (0);
    });
    add (C808, "BAJO ACID MALIANTE", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.7f).mono (0.08f, true).f1 (LP24, 350, 0.75f, 0.4f)
         .env (2, 0.001f, 0.22f, 0.1f, 0.1f).m (sEnv2, "f1_cut", 0.45f).m (sVel, "f1_res", 0.15f)
         .dist (DURO, 0.35f, 0.6f).dly (D_8D, 0.12f, 0.3f).rev (0);
    });
    add (C808, "BAJO DIGITAL 8 BIT", [] (P& p) {
        p.osc (1, CHIP, 0.4f, 0.6f).osc (2, CHIP, 0.9f, 0.5f).tune (2, -12).mono().f1 (LP12, 3000, 0.1f)
         .amp (0.001f, 0.3f, 0.7f, 0.08f).rev (0);
    });
    add (C808, "BAJO WAVEFOLD SUCIO", [] (P& p) {
        p.osc (1, FOLD, 0.2f, 0.65f).osc (2, BASICO, SIN, 0.5f).tune (2, -12).to (2, DIRECTO).mono (0.05f)
         .f1 (LP24, 1200, 0.25f).env (2, 0.001f, 0.4f, 0.2f, 0.2f).m (sEnv2, "o1_pos", 0.45f).m (sModW, "o1_pos", 0.4f).rev (0);
    });
    add (C808, "BAJO ROMÁNTICO BACHATÓN", [] (P& p) {
        p.osc (1, GUITARRA, 0.25f, 0.6f).osc (2, BASICO, SIN, 0.6f).tune (2, -12).to (2, DIRECTO).mono (0.03f)
         .f1 (LP24, 800, 0.1f).amp (0.002f, 0.8f, 0.2f, 0.2f).env (2, 0.001f, 0.3f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.2f).rev (0.05f);
    });
    add (C808, "SUB CON GOLPE 808", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.85f).osc (2, BASICO, TRI, 0.3f).tune (2, 12).mono (0.06f).f1 (LP24, 1600, 0.05f)
         .amp (0.001f, 3.0f, 0.5f, 0.3f).env (3, 0.001f, 0.07f, 0.0f, 0.07f).m (sEnv3, "o1_semi", st (12)).m (sEnv3, "o2_lvl", -0.3f)
         .dist (SUAVE, 0.25f, 0.5f).rev (0);
    });

    // =====================================================================================
    // PLUCKS — el gancho más común del género (bancos comerciales: la categoría más grande)
    // =====================================================================================
    add (CPLK, "PLUCK REGGAETÓN BÁSICO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.6f).uni (1, 3, 0.15f).osc (2, BASICO, SQR, 0.35f).tune (2, 12)
         .f1 (LP24, 500, 0.25f, 0.0f, 0.3f).env (2, 0.001f, 0.28f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.42f)
         .amp (0.001f, 0.45f, 0.0f, 0.25f).dly (D_8D, 0.2f, 0.3f).rev (0.18f);
    });
    add (CPLK, "PLUCK PERREO 2005", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.65f).f1 (LP12, 700, 0.3f, 0.0f, 0.4f).env (2, 0.001f, 0.2f, 0.0f, 0.15f)
         .m (sEnv2, "f1_cut", 0.35f).amp (0.001f, 0.35f, 0.0f, 0.2f).rev (0.15f, 0.4f);
    });
    add (CPLK, "PLUCK CRISTAL", [] (P& p) {
        p.osc (1, GLASS, 0.2f, 0.65f).osc (2, BASICO, SIN, 0.3f).tune (2, 12)
         .env (2, 0.001f, 0.5f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 0.55f).amp (0.001f, 0.8f, 0.0f, 0.5f)
         .f1 (SLP12, 9000).dly (D_8D, 0.22f, 0.4f).rev (0.28f, 0.7f);
    });
    add (CPLK, "PLUCK MELÓDICO MEDELLÍN", [] (P& p) {
        p.osc (1, SIERRA, 0.4f, 0.55f).uni (1, 4, 0.18f, 0.8f).osc (2, BASICO, TRI, 0.4f).tune (2, 12)
         .f1 (LP24, 600, 0.2f, 0.0f, 0.4f).env (2, 0.001f, 0.35f, 0.05f, 0.25f).m (sEnv2, "f1_cut", 0.38f)
         .amp (0.001f, 0.6f, 0.0f, 0.35f).cho (0.25f).dly (D_8D, 0.22f, 0.35f).rev (0.22f, 0.6f);
    });
    add (CPLK, "PLUCK BELL HÍBRIDO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).osc (2, MARIMBA, 0.4f, 0.5f).tune (2, 12)
         .f1 (LP24, 900, 0.2f).env (2, 0.001f, 0.25f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.35f).m (sEnv2, "o2_pos", 0.3f)
         .amp (0.001f, 0.7f, 0.0f, 0.4f).dly (D_8, 0.15f, 0.3f).rev (0.25f);
    });
    add (CPLK, "PLUCK SUPERSAW", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.55f).uni (1, 7, 0.32f, 1.0f).f1 (LP24, 700, 0.2f, 0.0f, 0.3f)
         .env (2, 0.001f, 0.3f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.4f).amp (0.001f, 0.5f, 0.0f, 0.3f)
         .dly (D_8D, 0.2f, 0.35f).rev (0.25f, 0.65f);
    });
    add (CPLK, "PLUCK CORTO STACCATO", [] (P& p) {
        p.osc (1, PWM, 0.3f, 0.65f).f1 (LP24, 800, 0.3f, 0.0f, 0.5f).env (2, 0.001f, 0.1f, 0.0f, 0.08f)
         .m (sEnv2, "f1_cut", 0.4f).amp (0.001f, 0.16f, 0.0f, 0.1f).rev (0.12f, 0.35f);
    });
    add (CPLK, "PLUCK DIGITAL BLEEP", [] (P& p) {
        p.osc (1, DIGI, 0.5f, 0.6f).f1 (LP12, 1800, 0.25f).env (2, 0.001f, 0.15f, 0.0f, 0.1f).m (sEnv2, "o1_pos", 0.4f)
         .amp (0.001f, 0.22f, 0.0f, 0.15f).dly (D_16, 0.2f, 0.3f).rev (0.12f);
    });
    add (CPLK, "PLUCK FRUITY 2000", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.5f).osc (2, BASICO, SAW, 0.45f).tune (2, 0, 12)
         .f1 (LP12, 1600, 0.2f).env (2, 0.001f, 0.18f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.3f)
         .amp (0.001f, 0.3f, 0.0f, 0.15f).rev (0.1f, 0.3f);
    });
    add (CPLK, "PLUCK HARD SYNC", [] (P& p) {
        p.osc (1, SYNC, 0.2f, 0.6f).env (2, 0.001f, 0.25f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.6f)
         .f1 (LP24, 3500, 0.15f).amp (0.001f, 0.4f, 0.0f, 0.25f).dly (D_8D, 0.18f, 0.3f).rev (0.18f);
    });
    add (CPLK, "PLUCK PIZZICATO SINTÉTICO", [] (P& p) {
        p.osc (1, CUERDAS, 0.35f, 0.6f).uni (1, 2, 0.1f).f1 (LP24, 900, 0.1f, 0.0f, 0.5f)
         .env (2, 0.001f, 0.12f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.35f).amp (0.001f, 0.25f, 0.0f, 0.2f).rev (0.2f, 0.5f);
    });
    add (CPLK, "PLUCK GOMITA", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.6f).osc (2, BASICO, SIN, 0.5f).tune (2, 12).env (3, 0.001f, 0.03f, 0.0f, 0.03f)
         .m (sEnv3, "o1_semi", st (12)).m (sEnv3, "o2_semi", st (12)).f1 (LP24, 3000, 0.1f)
         .amp (0.001f, 0.3f, 0.0f, 0.2f).rev (0.15f);
    });
    add (CPLK, "PLUCK FM VIDRIO", [] (P& p) {
        p.osc (1, FMMET, 0.15f, 0.55f).env (2, 0.001f, 0.35f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.5f)
         .f1 (SLP12, 7000).amp (0.001f, 0.6f, 0.0f, 0.4f).cho (0.2f).rev (0.3f, 0.65f);
    });
    add (CPLK, "PLUCK LO-FI CASETE", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.6f).f1 (LP24, 600, 0.2f, 0.0f, 0.3f).env (2, 0.001f, 0.3f, 0.0f, 0.2f)
         .m (sEnv2, "f1_cut", 0.3f).amp (0.001f, 0.5f, 0.0f, 0.3f)
         .lfo (1, L_SIN, 4.5f).m (sLfo1, "o1_fine", ct (12)).dist (CRUSH, 0.3f, 0.35f).eq (2, 0, -6).rev (0.2f);
    });
    add (CPLK, "PLUCK ATMOSFÉRICO", [] (P& p) {
        p.osc (1, SIERRA, 0.3f, 0.5f).uni (1, 5, 0.22f, 1.0f).osc (2, GLASS, 0.5f, 0.35f).tune (2, 12)
         .f1 (LP24, 700, 0.2f).env (2, 0.001f, 0.6f, 0.1f, 0.6f).m (sEnv2, "f1_cut", 0.35f)
         .amp (0.001f, 1.2f, 0.0f, 1.0f).dly (D_4T, 0.3f, 0.5f).rev (0.45f, 0.85f);
    });
    add (CPLK, "PLUCK DOBLE OCTAVA", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).osc (2, BASICO, SAW, 0.4f).tune (2, 12).osc (3, BASICO, SQR, 0.3f).tune (3, 24)
         .f1 (LP24, 650, 0.25f, 0.0f, 0.4f).env (2, 0.001f, 0.25f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.38f)
         .amp (0.001f, 0.45f, 0.0f, 0.25f).dly (D_8D, 0.18f).rev (0.2f);
    });
    add (CPLK, "PLUCK VOCAL CHOP", [] (P& p) {
        p.osc (1, VOCAL, 0.1f, 1.0f).env (2, 0.001f, 0.25f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.5f)
         .f1 (BP, 1800, 0.1f).f2 (LP24, 6000).serie().amp (0.001f, 0.35f, 0.0f, 0.2f).dly (D_8, 0.2f).rev (0.2f);
    });
    add (CPLK, "PLUCK RESONANTE", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.55f).f1 (LP24, 400, 0.72f, 0.2f, 0.5f).env (2, 0.001f, 0.22f, 0.0f, 0.15f)
         .m (sEnv2, "f1_cut", 0.45f).amp (0.001f, 0.35f, 0.0f, 0.2f).dly (D_8D, 0.2f, 0.35f).rev (0.18f);
    });
    add (CPLK, "PLUCK PWM SUAVE", [] (P& p) {
        p.osc (1, PWM, 0.1f, 0.6f).uni (1, 2, 0.12f).lfo (1, L_TRI, 0.6f, 0, 0, true).m (sLfo1, "o1_pos", 0.3f)
         .f1 (LP24, 1100, 0.15f, 0.0f, 0.4f).env (2, 0.001f, 0.35f, 0.0f, 0.3f).m (sEnv2, "f1_cut", 0.3f)
         .amp (0.001f, 0.55f, 0.0f, 0.35f).cho (0.3f).rev (0.25f);
    });
    add (CPLK, "PLUCK TROPICAL", [] (P& p) {
        p.osc (1, STEEL, 0.4f, 0.55f).osc (2, BASICO, SAW, 0.35f).f1 (LP24, 1200, 0.15f)
         .env (2, 0.001f, 0.2f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.3f).amp (0.001f, 0.5f, 0.0f, 0.3f)
         .dly (D_8D, 0.22f, 0.35f).rev (0.25f, 0.6f);
    });

    // =====================================================================================
    // CAMPANAS Y MALLETS — marimba, xilófono, kalimba, steel drum, caja de música
    // =====================================================================================
    add (CMAL, "MARIMBA CLÁSICA", [] (P& p) {
        p.osc (1, MARIMBA, 0.25f, 0.75f).env (2, 0.001f, 0.25f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.4f)
         .f1 (SLP12, 6000, 0.1f).amp (0.001f, 0.55f, 0.0f, 0.35f).m (sVel, "o1_pos", 0.15f).rev (0.18f, 0.45f);
    });
    add (CMAL, "MARIMBA BACHATÓN", [] (P& p) {
        p.osc (1, MARIMBA, 0.15f, 0.7f).osc (2, BASICO, SIN, 0.3f).tune (2, 12)
         .env (2, 0.001f, 0.3f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.45f).amp (0.001f, 0.7f, 0.0f, 0.4f)
         .dly (D_8D, 0.18f, 0.3f).rev (0.25f, 0.55f);
    });
    add (CMAL, "XILÓFONO BRILLANTE", [] (P& p) {
        p.osc (1, MARIMBA, 0.5f, 0.6f).tune (1, 12).osc (2, BASICO, SIN, 0.3f).tune (2, 24)
         .env (2, 0.001f, 0.12f, 0.0f, 0.1f).m (sEnv2, "o1_pos", 0.4f).amp (0.001f, 0.3f, 0.0f, 0.2f).rev (0.2f, 0.4f);
    });
    add (CMAL, "KALIMBA DE MADRUGADA", [] (P& p) {
        p.osc (1, KALIMBA, 0.3f, 0.75f).env (2, 0.001f, 0.15f, 0.0f, 0.1f).m (sEnv2, "o1_pos", 0.6f)
         .amp (0.001f, 0.9f, 0.0f, 0.5f).f1 (SLP12, 7000).dly (D_8D, 0.2f, 0.35f).rev (0.3f, 0.6f);
    });
    add (CMAL, "KALIMBA LO-FI", [] (P& p) {
        p.osc (1, KALIMBA, 0.2f, 0.75f).env (2, 0.001f, 0.1f, 0.0f, 0.1f).m (sEnv2, "o1_pos", 0.5f)
         .amp (0.001f, 0.7f, 0.0f, 0.4f).lfo (1, L_SIN, 3.8f).m (sLfo1, "o1_fine", ct (10))
         .f1 (LP12, 3500, 0.1f).dist (CRUSH, 0.25f, 0.3f).rev (0.25f);
    });
    add (CMAL, "STEEL DRUM CARIBE", [] (P& p) {
        p.osc (1, STEEL, 0.5f, 0.75f).env (2, 0.001f, 0.18f, 0.0f, 0.15f).m (sEnv2, "o1_pos", 0.4f)
         .amp (0.002f, 0.65f, 0.0f, 0.4f).f1 (SLP12, 7000).rev (0.2f, 0.5f);
    });
    add (CMAL, "STEEL DRUM DANCEHALL", [] (P& p) {
        p.osc (1, STEEL, 0.7f, 0.65f).osc (2, BASICO, SIN, 0.35f).tune (2, 12).env (3, 0.001f, 0.02f, 0.0f, 0.02f)
         .m (sEnv3, "o1_semi", st (2)).amp (0.001f, 0.45f, 0.0f, 0.3f).dly (D_8D, 0.2f, 0.3f).rev (0.18f);
    });
    add (CMAL, "CAJA DE MÚSICA", [] (P& p) {
        p.osc (1, CAJA, 0.4f, 0.7f).tune (1, 12).env (2, 0.001f, 0.2f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.4f)
         .amp (0.001f, 1.4f, 0.0f, 0.9f).rev (0.35f, 0.7f, 0.3f);
    });
    add (CMAL, "CAMPANA SAFAERA", [] (P& p) {
        p.osc (1, FMMET, 0.25f, 0.55f).osc (2, CAJA, 0.6f, 0.4f).tune (2, 12)
         .env (2, 0.001f, 0.6f, 0.0f, 0.4f).m (sEnv2, "o1_pos", 0.4f).amp (0.001f, 1.8f, 0.0f, 1.2f)
         .dly (D_4T, 0.2f, 0.4f).rev (0.35f, 0.75f);
    });
    add (CMAL, "CAMPANA TRAP OSCURA", [] (P& p) {
        p.osc (1, FMMET, 0.4f, 0.55f).osc (2, BASICO, SIN, 0.4f).tune (2, -12)
         .env (2, 0.001f, 0.3f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 0.3f).amp (0.001f, 1.5f, 0.0f, 1.0f)
         .f1 (LP24, 4000, 0.1f).dly (D_8D, 0.18f, 0.4f).rev (0.3f, 0.7f, 0.6f);
    });
    add (CMAL, "VIBRÁFONO NOCTURNO", [] (P& p) {
        p.osc (1, MARIMBA, 0.05f, 0.65f).osc (2, BASICO, SIN, 0.35f).tune (2, 24)
         .amp (0.001f, 2.0f, 0.0f, 1.2f).lfo (1, L_SIN, 5.0f, 0, 0, true).m (sLfo1, "o1_lvl", 0.12f).m (sLfo1, "o2_lvl", 0.08f)
         .rev (0.3f, 0.65f);
    });
    add (CMAL, "GLOCKENSPIEL", [] (P& p) {
        p.osc (1, CAJA, 0.8f, 0.6f).tune (1, 24).amp (0.001f, 0.9f, 0.0f, 0.6f).f1 (HP, 400).rev (0.28f, 0.55f);
    });
    add (CMAL, "CAMPANITAS FM", [] (P& p) {
        p.osc (1, FMORG, 0.6f, 0.55f).tune (1, 12).env (2, 0.001f, 0.4f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 0.4f)
         .amp (0.001f, 1.0f, 0.0f, 0.7f).cho (0.2f).dly (D_8D, 0.25f, 0.4f).rev (0.3f, 0.7f);
    });
    add (CMAL, "MALLET SINTÉTICO", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.6f).osc (2, BASICO, SIN, 0.4f).tune (2, 19)
         .amp (0.001f, 0.45f, 0.0f, 0.3f).env (2, 0.001f, 0.08f, 0.0f, 0.08f).m (sEnv2, "o2_lvl", 0.3f).rev (0.2f);
    });

    // =====================================================================================
    // LEADS
    // =====================================================================================
    add (CLEAD, "LEAD CUADRADA 2000", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.55f).osc (2, BASICO, SQR, 0.4f).tune (2, 0, 10).mono (0.06f)
         .f1 (LP12, 3200, 0.15f).amp (0.003f, 0.3f, 0.85f, 0.12f)
         .lfo (1, L_SIN, 5.5f, 0.0f, 0.4f).m (sLfo1, "o1_fine", ct (18)).m (sLfo1, "o2_fine", ct (18)).rev (0.15f);
    });
    add (CLEAD, "LEAD SIERRA MALIANTEO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.55f).uni (1, 3, 0.15f).mono (0.1f).f1 (LP24, 2800, 0.25f)
         .amp (0.003f, 0.4f, 0.8f, 0.15f).dly (D_8D, 0.18f, 0.35f).rev (0.15f);
    });
    add (CLEAD, "LEAD SUPERSAW HIMNO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 8, 0.38f, 1.0f).osc (2, BASICO, SAW, 0.35f).tune (2, 12).uni (2, 4, 0.3f, 1.0f)
         .poly (6).f1 (LP24, 5000, 0.1f).amp (0.005f, 0.5f, 0.85f, 0.3f).cho (0.2f).dly (D_8D, 0.2f).rev (0.3f, 0.75f);
    });
    add (CLEAD, "LEAD LASER ZAPP", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.55f).mono (0.05f).env (3, 0.001f, 0.09f, 0.0f, 0.05f).m (sEnv3, "o1_semi", st (12))
         .f1 (LP12, 4000, 0.3f).amp (0.002f, 0.3f, 0.7f, 0.1f).dly (D_16, 0.2f, 0.4f).rev (0.15f);
    });
    add (CLEAD, "LEAD SINTE ROMÁNTICO", [] (P& p) {
        p.osc (1, PWM, 0.2f, 0.55f).uni (1, 2, 0.12f).mono (0.15f, true)
         .lfo (1, L_TRI, 0.5f, 0, 0, true).m (sLfo1, "o1_pos", 0.25f).lfo (2, L_SIN, 5.0f, 0.0f, 0.6f).m (sLfo2, "o1_fine", ct (20))
         .f1 (LP24, 2500, 0.2f).amp (0.02f, 0.4f, 0.85f, 0.25f).cho (0.25f).dly (D_8D, 0.2f).rev (0.25f, 0.6f);
    });
    add (CLEAD, "LEAD FM CHILLÓN", [] (P& p) {
        p.osc (1, FMMET, 0.55f, 0.5f).mono (0.08f).f1 (LP24, 6000, 0.1f).m (sModW, "o1_pos", 0.4f)
         .amp (0.002f, 0.3f, 0.8f, 0.15f).dly (D_8, 0.15f).rev (0.15f);
    });
    add (CLEAD, "LEAD HARD SYNC GRITÓN", [] (P& p) {
        p.osc (1, SYNC, 0.35f, 0.55f).mono (0.08f).env (2, 0.001f, 0.6f, 0.2f, 0.3f).m (sEnv2, "o1_pos", 0.4f)
         .m (sModW, "o1_pos", 0.3f).f1 (LP24, 5000, 0.15f).amp (0.002f, 0.4f, 0.85f, 0.15f).dist (SUAVE, 0.3f, 0.5f).rev (0.12f);
    });
    add (CLEAD, "LEAD VOCAL OH-AH", [] (P& p) {
        p.osc (1, VOCAL, 0.0f, 0.6f).uni (1, 2, 0.1f).mono (0.12f).lfo (1, L_TRI, 0.4f, 0, 0, true).m (sLfo1, "o1_pos", 0.4f)
         .m (sModW, "o1_pos", 0.5f).f1 (LP24, 5000).amp (0.01f, 0.3f, 0.9f, 0.2f).dly (D_8D, 0.18f).rev (0.2f);
    });
    add (CLEAD, "LEAD CHIPTUNE", [] (P& p) {
        p.osc (1, CHIP, 0.3f, 0.5f).mono (0.03f).lfo (1, L_SQR, 12.0f, 0, 0.25f).m (sLfo1, "o1_semi", st (6))
         .f1off().amp (0.001f, 0.2f, 0.8f, 0.05f).rev (0.1f, 0.3f);
    });
    add (CLEAD, "LEAD SILBIDO", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.6f).tune (1, 12).noise (0.05f, 1, F1).mono (0.12f)
         .lfo (1, L_SIN, 5.5f, 0.1f, 0.3f).m (sLfo1, "o1_fine", ct (25)).f1 (BP, 2500, 0.2f, 0.0f, 1.0f).f1off()
         .amp (0.04f, 0.3f, 0.9f, 0.2f).rev (0.3f, 0.6f);
    });
    add (CLEAD, "LEAD PORTAMENTO TRAP", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).osc (2, BASICO, TRI, 0.4f).tune (2, -12).mono (0.25f, true)
         .f1 (LP24, 3000, 0.2f).amp (0.005f, 0.4f, 0.9f, 0.2f).dist (SUAVE, 0.25f, 0.4f).dly (D_8D, 0.22f, 0.4f).rev (0.25f);
    });
    add (CLEAD, "LEAD DIGITAL SUCIO", [] (P& p) {
        p.osc (1, DIGI, 0.7f, 0.55f).mono (0.06f).m (sModW, "o1_pos", 0.3f).f1 (LP12, 3500, 0.3f)
         .amp (0.002f, 0.3f, 0.85f, 0.12f).dist (CRUSH, 0.4f, 0.5f).rev (0.1f);
    });
    add (CLEAD, "LEAD WAVEFOLD", [] (P& p) {
        p.osc (1, FOLD, 0.3f, 0.55f).mono (0.08f).lfo (1, L_SIN, 0.3f, 0, 0, true).m (sLfo1, "o1_pos", 0.2f)
         .m (sModW, "o1_pos", 0.5f).f1 (LP24, 6000).amp (0.003f, 0.3f, 0.85f, 0.15f).dly (D_8D, 0.18f).rev (0.18f);
    });
    add (CLEAD, "LEAD QUINTAS", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).osc (2, BASICO, SAW, 0.4f).tune (2, 7).mono (0.08f).f1 (LP24, 2600, 0.2f)
         .amp (0.003f, 0.4f, 0.8f, 0.15f).dly (D_8D, 0.18f).rev (0.18f);
    });
    add (CLEAD, "LEAD ARRABALERO", [] (P& p) {
        p.osc (1, METALES, 0.5f, 0.55f).uni (1, 2, 0.12f).mono (0.1f).env (2, 0.02f, 0.3f, 0.6f, 0.2f).m (sEnv2, "o1_pos", 0.3f)
         .f1 (LP24, 3500, 0.15f).amp (0.01f, 0.3f, 0.85f, 0.15f).dist (SUAVE, 0.2f, 0.4f).rev (0.18f);
    });
    add (CLEAD, "LEAD GLIDE SIRENA", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.6f).osc (2, BASICO, SQR, 0.25f).tune (2, 12).mono (0.4f, true).bend (12)
         .f1 (LP24, 3500).amp (0.01f, 0.3f, 0.9f, 0.3f).dly (D_4T, 0.2f, 0.4f).rev (0.25f);
    });
    add (CLEAD, "LEAD PERREO NEÓN", [] (P& p) {
        p.osc (1, SIERRA, 0.8f, 0.5f).uni (1, 5, 0.25f, 0.9f).osc (2, BASICO, SQR, 0.3f).tune (2, -12).mono (0.08f)
         .f1 (LP24, 3000, 0.25f).env (2, 0.001f, 0.3f, 0.3f, 0.2f).m (sEnv2, "f1_cut", 0.2f)
         .amp (0.002f, 0.4f, 0.85f, 0.2f).pha (0.25f).dly (D_8D, 0.2f).rev (0.22f);
    });
    add (CLEAD, "LEAD MELÓDICO BELLAKEO", [] (P& p) {
        p.osc (1, PWM, 0.45f, 0.5f).osc (2, GLASS, 0.6f, 0.3f).tune (2, 12).mono (0.1f)
         .lfo (1, L_SIN, 5.0f, 0.0f, 0.5f).m (sLfo1, "o1_fine", ct (15)).f1 (LP24, 3200, 0.15f)
         .amp (0.005f, 0.3f, 0.85f, 0.2f).dly (D_8D, 0.22f, 0.35f).rev (0.25f, 0.6f);
    });

    // =====================================================================================
    // FLAUTAS Y VIENTOS
    // =====================================================================================
    add (CFLA, "FLAUTA DE PAN", [] (P& p) {
        p.osc (1, FLAUTA, 0.15f, 0.7f).noise (0.06f, 1, F2).f2 (BP, 2500, 0.3f, 0.0f, 1.0f)
         .lfo (1, L_SIN, 5.0f, 0.1f, 0.4f).m (sLfo1, "o1_fine", ct (14)).env (2, 0.03f, 0.15f, 0.0f, 0.1f).m (sEnv2, "smp_lvl", 0.15f)
         .amp (0.05f, 0.3f, 0.85f, 0.3f).poly (4).rev (0.3f, 0.6f);
    });
    add (CFLA, "FLAUTA ANDINA SINTE", [] (P& p) {
        p.osc (1, FLAUTA, 0.35f, 0.65f).osc (2, BASICO, SIN, 0.2f).tune (2, 12).noise (0.05f, 1, F2).f2 (BP, 3000, 0.2f, 0.0f, 1.0f)
         .lfo (1, L_SIN, 5.5f, 0.1f, 0.35f).m (sLfo1, "o1_fine", ct (18)).mono (0.06f)
         .amp (0.04f, 0.25f, 0.9f, 0.2f).dly (D_8D, 0.18f, 0.3f).rev (0.25f, 0.55f);
    });
    add (CFLA, "FLAUTA SAMPLEADA 2017", [] (P& p) {
        p.osc (1, FLAUTA, 0.25f, 0.7f).uni (1, 2, 0.08f, 0.5f).noise (0.04f, 1, F1).mono (0.04f)
         .f1 (LP24, 4500, 0.1f).lfo (1, L_SIN, 5.2f, 0.1f, 0.25f).m (sLfo1, "o1_fine", ct (12))
         .amp (0.02f, 0.2f, 0.9f, 0.15f).eq (0, 2, 2).rev (0.18f);
    });
    add (CFLA, "OCARINA", [] (P& p) {
        p.osc (1, BASICO, 0.08f, 0.7f).tune (1, 12).noise (0.03f, 1, F1).f1 (LP12, 3000)
         .lfo (1, L_SIN, 4.8f, 0.1f, 0.5f).m (sLfo1, "o1_fine", ct (12)).amp (0.06f, 0.3f, 0.9f, 0.25f).rev (0.3f, 0.6f);
    });
    add (CFLA, "FLAUTÍN AGUDO", [] (P& p) {
        p.osc (1, FLAUTA, 0.45f, 0.6f).tune (1, 12).noise (0.04f, 1, F1).mono (0.05f).f1 (SLP12, 8000)
         .lfo (1, L_SIN, 6.0f, 0.1f, 0.3f).m (sLfo1, "o1_fine", ct (16)).amp (0.03f, 0.2f, 0.9f, 0.15f).rev (0.22f);
    });
    add (CFLA, "ACORDEÓN VALLENATO", [] (P& p) {
        p.osc (1, ACORDEON, 0.4f, 0.55f).osc (2, ACORDEON, 0.4f, 0.45f).tune (2, 0, 14).osc (3, ACORDEON, 0.6f, 0.3f).tune (3, 12)
         .f1 (LP24, 4500, 0.1f).amp (0.03f, 0.3f, 0.9f, 0.15f).lfo (1, L_SIN, 6.0f).m (sLfo1, "o1_lvl", 0.06f).rev (0.15f);
    });
    add (CFLA, "ACORDEÓN BACHATA", [] (P& p) {
        p.osc (1, ACORDEON, 0.6f, 0.55f).osc (2, ACORDEON, 0.6f, 0.45f).tune (2, 0, -12)
         .f1 (LP24, 3500, 0.1f).amp (0.04f, 0.3f, 0.85f, 0.2f).cho (0.25f).rev (0.2f);
    });
    add (CFLA, "MELÓDICA", [] (P& p) {
        p.osc (1, ACORDEON, 0.25f, 0.6f).noise (0.03f, 1, F1).f1 (LP12, 3500, 0.1f)
         .amp (0.03f, 0.3f, 0.85f, 0.15f).rev (0.18f);
    });
    add (CFLA, "CLARINETE SINTE", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.6f).f1 (LP12, 1800, 0.1f, 0.0f, 0.6f).env (2, 0.08f, 0.3f, 0.6f, 0.2f).m (sEnv2, "f1_cut", 0.15f)
         .lfo (1, L_SIN, 5.0f, 0.1f, 0.5f).m (sLfo1, "o1_fine", ct (10)).mono (0.05f).amp (0.05f, 0.3f, 0.9f, 0.2f).rev (0.2f);
    });
    add (CFLA, "SAX SINTE SALSERO", [] (P& p) {
        p.osc (1, METALES, 0.45f, 0.6f).osc (2, BASICO, SAW, 0.25f).mono (0.06f).f1 (BP, 1400, 0.35f, 0.2f, 0.5f)
         .f2 (LP24, 4500).serie().env (2, 0.04f, 0.3f, 0.6f, 0.2f).m (sEnv2, "f1_cut", 0.15f)
         .lfo (1, L_SIN, 5.0f, 0.1f, 0.4f).m (sLfo1, "o1_fine", ct (15)).amp (0.03f, 0.3f, 0.85f, 0.15f).dist (SUAVE, 0.2f, 0.4f).rev (0.2f);
    });

    // =====================================================================================
    // METALES Y STABS
    // =====================================================================================
    add (CBRS, "STAB DE METALES", [] (P& p) {
        p.osc (1, METALES, 0.55f, 0.55f).uni (1, 3, 0.15f).osc (2, METALES, 0.55f, 0.4f).tune (2, 12)
         .f1 (LP24, 1200, 0.15f).env (2, 0.01f, 0.2f, 0.3f, 0.2f).m (sEnv2, "f1_cut", 0.35f)
         .amp (0.008f, 0.3f, 0.5f, 0.2f).rev (0.2f, 0.5f);
    });
    add (CBRS, "ORQUESTA HIT", [] (P& p) {
        p.osc (1, CUERDAS, 0.8f, 0.5f).uni (1, 4, 0.2f, 1.0f).osc (2, METALES, 0.7f, 0.45f).tune (2, -12)
         .osc (3, CORO, 0.3f, 0.35f).tune (3, 12).noise (0.12f, 0, F1).env (2, 0.001f, 0.05f, 0.0f, 0.05f).m (sEnv2, "smp_lvl", 0.3f)
         .f1 (LP24, 6000, 0.1f).amp (0.001f, 0.5f, 0.0f, 0.4f).rev (0.35f, 0.8f);
    });
    add (CBRS, "ORQUESTA HIT 90S", [] (P& p) {
        p.osc (1, METALES, 0.8f, 0.55f).uni (1, 3, 0.18f).osc (2, CUERDAS, 0.7f, 0.45f).tune (2, 12).osc (3, BASICO, SIN, 0.4f).tune (3, -12)
         .amp (0.001f, 0.4f, 0.0f, 0.3f).dist (CRUSH, 0.35f, 0.4f).rev (0.3f, 0.7f);
    });
    add (CBRS, "METALES SINTÉTICOS 80S", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 3, 0.18f).osc (2, BASICO, SAW, 0.4f).tune (2, 0, 8)
         .f1 (LP24, 900, 0.1f, 0.0f, 0.4f).env (2, 0.06f, 0.3f, 0.5f, 0.3f).m (sEnv2, "f1_cut", 0.3f)
         .amp (0.05f, 0.3f, 0.85f, 0.3f).cho (0.25f).rev (0.25f);
    });
    add (CBRS, "TROMPETA SINTE", [] (P& p) {
        p.osc (1, METALES, 0.4f, 0.6f).mono (0.04f).env (2, 0.05f, 0.25f, 0.5f, 0.2f).m (sEnv2, "o1_pos", 0.3f)
         .env (3, 0.001f, 0.04f, 0.0f, 0.04f).m (sEnv3, "o1_semi", st (-1)).lfo (1, L_SIN, 5.5f, 0.1f, 0.5f).m (sLfo1, "o1_fine", ct (12))
         .f1 (LP24, 4000, 0.1f).amp (0.03f, 0.3f, 0.85f, 0.15f).rev (0.2f);
    });
    add (CBRS, "SECCIÓN DE METALES SALSA", [] (P& p) {
        p.osc (1, METALES, 0.6f, 0.5f).uni (1, 4, 0.2f, 0.9f).osc (2, METALES, 0.5f, 0.35f).tune (2, -12)
         .f1 (LP24, 1500, 0.1f).env (2, 0.02f, 0.25f, 0.4f, 0.2f).m (sEnv2, "f1_cut", 0.3f).m (sVel, "f1_cut", 0.15f)
         .amp (0.015f, 0.3f, 0.7f, 0.2f).rev (0.22f, 0.55f);
    });
    add (CBRS, "STAB DE ACORDE HOUSE", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).uni (1, 4, 0.2f).osc (2, BASICO, SQR, 0.35f).tune (2, 12)
         .f1 (LP24, 1400, 0.3f).env (2, 0.001f, 0.15f, 0.0f, 0.15f).m (sEnv2, "f1_cut", 0.35f)
         .amp (0.001f, 0.25f, 0.0f, 0.2f).dly (D_8D, 0.2f, 0.3f).rev (0.2f);
    });
    add (CBRS, "STAB RAVE 2000", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).uni (1, 6, 0.35f, 1.0f).osc (2, BASICO, SAW, 0.35f).tune (2, 7).uni (2, 3, 0.3f)
         .f1 (LP24, 2000, 0.25f).env (2, 0.001f, 0.2f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.3f)
         .amp (0.001f, 0.3f, 0.0f, 0.25f).rev (0.25f, 0.6f);
    });
    add (CBRS, "CORNETA DE ESTADIO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 4, 0.25f).osc (2, BASICO, SAW, 0.4f).tune (2, 4).osc (3, BASICO, SAW, 0.4f).tune (3, 7)
         .mono().env (3, 0.001f, 0.5f, 0.0f, 0.3f).m (sEnv3, "o1_semi", st (-2)).m (sEnv3, "o2_semi", st (-2)).m (sEnv3, "o3_semi", st (-2))
         .f1 (BP, 1100, 0.3f, 0.3f).amp (0.005f, 0.6f, 0.7f, 0.25f).dist (DURO, 0.4f, 0.6f).rev (0.25f);
    });
    add (CBRS, "TROMBÓN GRAVE", [] (P& p) {
        p.osc (1, METALES, 0.3f, 0.65f).tune (1, -12).mono (0.06f).env (2, 0.08f, 0.3f, 0.5f, 0.2f).m (sEnv2, "o1_pos", 0.35f)
         .f1 (LP24, 2000, 0.1f).amp (0.06f, 0.3f, 0.85f, 0.2f).rev (0.18f);
    });

    // =====================================================================================
    // CUERDAS
    // =====================================================================================
    add (CSTR, "CUERDAS 2004", [] (P& p) {
        p.osc (1, CUERDAS, 0.55f, 0.55f).uni (1, 5, 0.22f, 1.0f).osc (2, CUERDAS, 0.45f, 0.35f).tune (2, 12).uni (2, 3, 0.2f)
         .f1 (LP24, 4500, 0.1f).amp (0.25f, 0.5f, 0.85f, 0.6f).cho (0.3f).rev (0.35f, 0.7f);
    });
    add (CSTR, "CUERDAS ROMÁNTICAS", [] (P& p) {
        p.osc (1, CUERDAS, 0.4f, 0.55f).uni (1, 6, 0.25f, 1.0f).osc (2, SIERRA, 0.3f, 0.3f).uni (2, 4, 0.3f)
         .lfo (1, L_SIN, 5.0f, 0.1f, 0.8f, true).m (sLfo1, "o1_fine", ct (8)).f1 (LP24, 3500, 0.1f)
         .amp (0.4f, 0.6f, 0.9f, 0.9f).cho (0.35f).rev (0.4f, 0.8f);
    });
    add (CSTR, "VIOLÍN SOLO SINTE", [] (P& p) {
        p.osc (1, CUERDAS, 0.65f, 0.6f).uni (1, 2, 0.06f).mono (0.08f, true).f1 (BP, 2000, 0.2f, 0.0f, 0.6f).f2 (LP24, 6000).serie()
         .lfo (1, L_SIN, 5.8f, 0.1f, 0.4f).m (sLfo1, "o1_fine", ct (20)).amp (0.08f, 0.3f, 0.9f, 0.3f).rev (0.3f, 0.65f);
    });
    add (CSTR, "PIZZICATO 2000", [] (P& p) {
        p.osc (1, CUERDAS, 0.5f, 0.6f).uni (1, 3, 0.12f).f1 (LP24, 2000, 0.1f, 0.0f, 0.5f)
         .env (2, 0.001f, 0.1f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.3f).amp (0.001f, 0.22f, 0.0f, 0.2f).rev (0.25f, 0.55f);
    });
    add (CSTR, "STACCATO DE CUERDAS", [] (P& p) {
        p.osc (1, CUERDAS, 0.7f, 0.85f).uni (1, 5, 0.2f, 1.0f).f1 (LP24, 4000, 0.1f)
         .amp (0.005f, 0.2f, 0.0f, 0.15f).rev (0.25f, 0.6f);
    });
    add (CSTR, "CUERDAS ÉPICAS INTRO", [] (P& p) {
        p.osc (1, CUERDAS, 0.75f, 0.5f).uni (1, 7, 0.28f, 1.0f).osc (2, CUERDAS, 0.6f, 0.4f).tune (2, -12).uni (2, 4, 0.25f)
         .osc (3, CORO, 0.2f, 0.25f).f1 (LP24, 2500, 0.1f).env (2, 1.0f, 1.0f, 0.8f, 1.0f).m (sEnv2, "f1_cut", 0.25f)
         .amp (0.6f, 0.8f, 0.9f, 1.4f).rev (0.45f, 0.9f);
    });
    add (CSTR, "CUERDAS FILTRADAS DEMBOW", [] (P& p) {
        p.osc (1, CUERDAS, 0.55f, 0.55f).uni (1, 5, 0.22f, 1.0f).f1 (LP24, 1200, 0.2f)
         .lfoSync (1, L_TRI, S_1BAR).m (sLfo1, "f1_cut", 0.2f).amp (0.1f, 0.5f, 0.85f, 0.5f).dem (0.55f).rev (0.3f, 0.7f);
    });
    add (CSTR, "CHELO SINTE", [] (P& p) {
        p.osc (1, CUERDAS, 0.35f, 0.65f).tune (1, -12).uni (1, 2, 0.06f).mono (0.08f, true).f1 (LP24, 2500, 0.1f)
         .lfo (1, L_SIN, 5.2f, 0.1f, 0.5f).m (sLfo1, "o1_fine", ct (14)).amp (0.1f, 0.3f, 0.9f, 0.4f).rev (0.28f, 0.65f);
    });
    add (CSTR, "CUERDAS SOLINA", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 4, 0.18f, 1.0f).osc (2, BASICO, SAW, 0.4f).tune (2, 12).uni (2, 4, 0.2f, 1.0f)
         .f1 (LP24, 3500, 0.05f).amp (0.2f, 0.5f, 0.9f, 0.6f).cho (0.6f, 0.4f, 0.6f).rev (0.3f, 0.7f);
    });
    add (CSTR, "ARPA SINTE", [] (P& p) {
        p.osc (1, GUITARRA, 0.6f, 0.65f).osc (2, BASICO, SIN, 0.3f).tune (2, 12).f1 (LP24, 3000, 0.05f, 0.0f, 0.5f)
         .amp (0.001f, 1.5f, 0.0f, 1.0f).rev (0.35f, 0.75f);
    });

    // =====================================================================================
    // TECLAS — piano, e-piano, órgano, clavecín (intros orquestales/ clavecín citadas)
    // =====================================================================================
    add (CKEY, "PIANO SINTE BALADA", [] (P& p) {
        p.osc (1, PIANO, 0.5f, 0.65f).osc (2, PIANO, 0.4f, 0.3f).tune (2, 12).m (sVel, "o1_pos", 0.3f)
         .env (2, 0.001f, 1.2f, 0.0f, 0.5f).m (sEnv2, "o1_pos", -0.3f).amp (0.001f, 3.0f, 0.0f, 0.6f).rev (0.25f, 0.65f);
    });
    add (CKEY, "PIANO LO-FI", [] (P& p) {
        p.osc (1, PIANO, 0.35f, 0.7f).env (2, 0.001f, 0.8f, 0.0f, 0.4f).m (sEnv2, "o1_pos", -0.2f)
         .lfo (1, L_SMOOTH, 0.6f, 0.5f, 0, true).m (sLfo1, "o1_fine", ct (10)).amp (0.001f, 2.2f, 0.0f, 0.5f)
         .f1 (LP24, 3500, 0.05f).dist (CRUSH, 0.25f, 0.3f).rev (0.25f);
    });
    add (CKEY, "PIANO DE INTRO", [] (P& p) {
        p.osc (1, PIANO, 0.7f, 0.65f).osc (2, BASICO, SIN, 0.3f).tune (2, -12).m (sVel, "o1_pos", 0.2f)
         .amp (0.001f, 4.0f, 0.0f, 1.2f).dly (D_4, 0.12f, 0.3f).rev (0.4f, 0.85f);
    });
    add (CKEY, "RHODES MADRUGADA", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.6f).osc (2, FMORG, 0.35f, 0.3f).tune (2, 12).env (2, 0.001f, 0.6f, 0.0f, 0.4f).m (sEnv2, "o2_lvl", 0.3f)
         .m (sVel, "o2_pos", 0.3f).amp (0.001f, 2.5f, 0.2f, 0.5f).lfo (1, L_SIN, 4.5f, 0, 0, true).m (sLfo1, "o1_pan", 0.3f)
         .cho (0.25f).rev (0.25f, 0.6f);
    });
    add (CKEY, "E-PIANO FM", [] (P& p) {
        p.osc (1, FMORG, 0.3f, 0.6f).env (2, 0.001f, 0.5f, 0.1f, 0.3f).m (sEnv2, "o1_pos", 0.4f).m (sVel, "o1_pos", 0.2f)
         .amp (0.001f, 2.0f, 0.2f, 0.4f).cho (0.3f).rev (0.2f);
    });
    add (CKEY, "WURLI SUCIO", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.6f).osc (2, BASICO, SQR, 0.15f).tune (2, 12).f1 (LP24, 2500, 0.1f)
         .m (sVel, "f1_cut", 0.2f).amp (0.001f, 1.5f, 0.2f, 0.3f).lfo (1, L_SIN, 5.5f, 0, 0, true).m (sLfo1, "o1_lvl", 0.1f)
         .dist (SUAVE, 0.35f, 0.5f).rev (0.18f);
    });
    add (CKEY, "ÓRGANO IGLESIA DE BARRIO", [] (P& p) {
        p.osc (1, ORGANO, 0.9f, 0.55f).osc (2, ORGANO, 0.5f, 0.3f).tune (2, -12).amp (0.02f, 0.3f, 1.0f, 0.4f)
         .rev (0.45f, 0.9f, 0.3f);
    });
    add (CKEY, "ÓRGANO ROTATIVO", [] (P& p) {
        p.osc (1, ORGANO, 0.6f, 0.6f).amp (0.005f, 0.3f, 1.0f, 0.08f).lfo (1, L_SIN, 6.5f, 0, 0, true)
         .m (sLfo1, "o1_pan", 0.5f).m (sLfo1, "o1_fine", ct (8)).m (sModW, "l1_rate", -0.3f).cho (0.3f, 0.6f).dist (SUAVE, 0.25f, 0.4f).rev (0.15f);
    });
    add (CKEY, "CLAVECÍN INTRO", [] (P& p) {
        p.osc (1, GUITARRA, 0.05f, 0.6f).osc (2, GUITARRA, 0.1f, 0.4f).tune (2, 12).f1 (HP, 300)
         .amp (0.001f, 1.0f, 0.0f, 0.3f).rev (0.3f, 0.7f);
    });
    add (CKEY, "CLAVINET FUNKY", [] (P& p) {
        p.osc (1, PWM, 0.75f, 0.6f).f1 (BP, 1500, 0.3f, 0.0f, 0.6f).env (2, 0.001f, 0.15f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.25f)
         .amp (0.001f, 0.6f, 0.1f, 0.1f).pha (0.25f).rev (0.1f);
    });
    add (CKEY, "TECLADO SINTE CHORDS", [] (P& p) {
        p.osc (1, SIERRA, 0.3f, 0.5f).uni (1, 3, 0.15f).osc (2, BASICO, SQR, 0.3f).tune (2, 12)
         .f1 (LP24, 1600, 0.15f).env (2, 0.001f, 0.6f, 0.3f, 0.4f).m (sEnv2, "f1_cut", 0.2f)
         .amp (0.002f, 0.8f, 0.5f, 0.4f).cho (0.3f).rev (0.25f);
    });

    // =====================================================================================
    // GUITARRAS — cuerdas pulsadas sintéticas (para guitarra real: usar el sampler)
    // =====================================================================================
    add (CGTR, "GUITARRA NYLON SINTE", [] (P& p) {
        p.osc (1, GUITARRA, 0.25f, 0.7f).f1 (LP24, 2500, 0.05f, 0.0f, 0.5f).env (2, 0.001f, 0.25f, 0.0f, 0.2f)
         .m (sEnv2, "f1_cut", 0.25f).m (sVel, "f1_cut", 0.15f).amp (0.001f, 1.2f, 0.0f, 0.4f).rev (0.22f, 0.55f);
    });
    add (CGTR, "REQUINTO BACHATA", [] (P& p) {
        p.osc (1, GUITARRA, 0.15f, 0.65f).tune (1, 12).osc (2, GUITARRA, 0.3f, 0.3f).tune (2, 12, 8)
         .f1 (LP24, 4000, 0.05f, 0.0f, 0.4f).amp (0.001f, 0.8f, 0.0f, 0.3f).cho (0.35f, 0.4f, 0.3f).dly (D_8, 0.12f).rev (0.25f);
    });
    add (CGTR, "GUITARRA ACÚSTICA LOOP", [] (P& p) {
        p.osc (1, GUITARRA, 0.35f, 0.6f).osc (2, GUITARRA, 0.5f, 0.3f).tune (2, 0, 6).pan (1, -0.3f).pan (2, 0.3f)
         .f1 (LP24, 3500, 0.05f).amp (0.001f, 1.5f, 0.0f, 0.5f).rev (0.2f, 0.5f);
    });
    add (CGTR, "CUATRO PUERTORRIQUEÑO", [] (P& p) {
        p.osc (1, GUITARRA, 0.1f, 0.6f).tune (1, 12).osc (2, GUITARRA, 0.1f, 0.4f).tune (2, 24)
         .f1 (HP, 250).f2 (LP24, 6000).serie().amp (0.001f, 0.7f, 0.0f, 0.3f).cho (0.2f).rev (0.2f);
    });
    add (CGTR, "GUITARRA ELÉCTRICA LIMPIA", [] (P& p) {
        p.osc (1, GUITARRA, 0.45f, 0.65f).f1 (LP24, 3000, 0.1f).amp (0.001f, 1.8f, 0.3f, 0.4f)
         .cho (0.35f).dly (D_8D, 0.18f, 0.3f).rev (0.25f);
    });
    add (CGTR, "GUITARRA TREMOLO", [] (P& p) {
        p.osc (1, GUITARRA, 0.4f, 0.65f).amp (0.001f, 2.0f, 0.4f, 0.5f).lfoSync (1, L_SIN, S_16).m (sLfo1, "o1_lvl", 0.3f)
         .f1 (LP24, 3500, 0.1f).rev (0.3f, 0.7f);
    });

    // =====================================================================================
    // PADS Y ATMÓSFERAS
    // =====================================================================================
    add (CPAD, "PAD AMBIENTAL NOCHE", [] (P& p) {
        p.osc (1, SIERRA, 0.4f, 0.5f).uni (1, 7, 0.3f, 1.0f).osc (2, CORO, 0.3f, 0.35f).uni (2, 3, 0.2f)
         .f1 (LP24, 1400, 0.1f).lfo (1, L_SMOOTH, 0.15f, 0.6f, 0, true).m (sLfo1, "f1_cut", 0.12f).m (sLfo1, "o2_pos", 0.4f)
         .amp (0.8f, 1.0f, 0.85f, 2.0f).cho (0.35f).rev (0.5f, 0.9f);
    });
    add (CPAD, "PAD CÁLIDO ANALÓGICO", [] (P& p) {
        p.osc (1, SIERRA, 0.3f, 0.5f).uni (1, 5, 0.2f, 1.0f).osc (2, PWM, 0.2f, 0.35f).tune (2, -12)
         .lfo (1, L_TRI, 0.3f, 0, 0, true).m (sLfo1, "o2_pos", 0.3f).f1 (LP24, 1600, 0.15f)
         .amp (0.5f, 1.0f, 0.85f, 1.5f).cho (0.4f).rev (0.4f, 0.8f);
    });
    add (CPAD, "PAD FILTRADO 100 HZ", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.55f).uni (1, 6, 0.3f, 1.0f).osc (2, BASICO, SAW, 0.4f).tune (2, 12).uni (2, 4, 0.3f, 1.0f)
         .f1 (LP24, 150, 0.2f).m (sModW, "f1_cut", 0.45f).amp (0.3f, 1.0f, 0.9f, 1.2f).rev (0.35f, 0.8f);
    });
    add (CPAD, "PAD DEMBOW PUMP", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.5f).uni (1, 6, 0.28f, 1.0f).f1 (LP24, 2200, 0.1f)
         .amp (0.05f, 0.5f, 0.9f, 0.5f).dem (0.75f).rev (0.3f, 0.7f);
    });
    add (CPAD, "PAD CRISTALINO", [] (P& p) {
        p.osc (1, GLASS, 0.5f, 0.45f).uni (1, 4, 0.2f, 1.0f).osc (2, CAJA, 0.4f, 0.25f).tune (2, 12)
         .lfo (1, L_TRI, 0.2f, 0, 0, true).m (sLfo1, "o1_pos", 0.3f).f1 (SLP12, 6000)
         .amp (0.6f, 1.0f, 0.8f, 2.0f).cho (0.3f).dly (D_4, 0.2f, 0.5f).rev (0.5f, 0.9f);
    });
    add (CPAD, "PAD OSCURO TRAP", [] (P& p) {
        p.osc (1, SIERRA, 0.2f, 0.5f).uni (1, 5, 0.22f, 1.0f).osc (2, BASICO, SIN, 0.4f).tune (2, -12)
         .f1 (LP24, 700, 0.25f).lfo (1, L_SMOOTH, 0.12f, 0.6f, 0, true).m (sLfo1, "f1_cut", 0.1f)
         .amp (0.7f, 1.0f, 0.85f, 1.8f).pha (0.25f, 0.1f).rev (0.45f, 0.85f, 0.6f);
    });
    add (CPAD, "PAD MOVIMIENTO WAVETABLE", [] (P& p) {
        p.osc (1, FMORG, 0.0f, 0.5f).uni (1, 4, 0.2f, 1.0f).osc (2, VOCAL, 0.0f, 0.35f).uni (2, 2, 0.15f)
         .lfo (1, L_TRI, 0.08f, 0, 0, true).m (sLfo1, "o1_pos", 0.6f).lfo (2, L_SIN, 0.11f, 0, 0, true).m (sLfo2, "o2_pos", 0.8f)
         .f1 (LP24, 3000, 0.1f).amp (0.8f, 1.0f, 0.85f, 2.0f).cho (0.3f).rev (0.45f, 0.85f);
    });
    add (CPAD, "PAD RUIDO DE CINTA", [] (P& p) {
        p.osc (1, SIERRA, 0.35f, 0.5f).uni (1, 5, 0.25f, 1.0f).noise (0.1f, 1, F2).f2 (BP, 3000, 0.1f)
         .f1 (LP24, 1800, 0.1f).lfo (1, L_SMOOTH, 0.5f, 0.6f, 0, true).m (sLfo1, "o1_fine", ct (8))
         .amp (0.6f, 1.0f, 0.85f, 1.5f).dist (CRUSH, 0.2f, 0.25f).rev (0.4f, 0.8f);
    });
    add (CPAD, "PAD AMANECER PLAYA", [] (P& p) {
        p.osc (1, CUERDAS, 0.3f, 0.45f).uni (1, 6, 0.25f, 1.0f).osc (2, FLAUTA, 0.4f, 0.3f).tune (2, 12)
         .f1 (LP24, 2500, 0.1f).amp (1.0f, 1.0f, 0.9f, 2.0f).cho (0.35f).rev (0.5f, 0.85f);
    });
    add (CPAD, "PAD SWEEP LENTO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 7, 0.3f, 1.0f).f1 (LP24, 1200, 0.4f)
         .lfo (1, L_SIN, 0.05f, 0, 0, true).m (sLfo1, "f1_cut", 0.15f).amp (0.8f, 1.0f, 0.9f, 2.0f)
         .pha (0.3f, 0.08f).rev (0.45f, 0.85f);
    });
    add (CPAD, "PAD CORAL ETÉREO", [] (P& p) {
        p.osc (1, CORO, 0.2f, 0.5f).uni (1, 5, 0.25f, 1.0f).osc (2, CORO, 0.6f, 0.35f).tune (2, 12).uni (2, 3, 0.2f)
         .lfo (1, L_SMOOTH, 0.1f, 0.6f, 0, true).m (sLfo1, "o1_pos", 0.4f).f1 (LP24, 4000, 0.1f)
         .amp (1.0f, 1.0f, 0.9f, 2.5f).rev (0.55f, 0.95f, 0.4f);
    });
    add (CPAD, "PAD BRILLANTE POP", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 8, 0.3f, 1.0f).osc (2, BASICO, SQR, 0.3f).tune (2, 12).uni (2, 3, 0.2f)
         .f1 (LP24, 5000, 0.1f).amp (0.2f, 0.8f, 0.9f, 1.0f).cho (0.3f).rev (0.35f, 0.75f);
    });
    add (CPAD, "ATMÓSFERA LLUVIA", [] (P& p) {
        p.osc (1, GLASS, 0.7f, 0.4f).uni (1, 3, 0.3f, 1.0f).noise (0.7f, 1, F1).f1 (BP, 2500, 0.15f)
         .lfo (1, L_SMOOTH, 0.3f, 0.5f, 0, true).m (sLfo1, "f1_cut", 0.15f).amp (0.7f, 1.0f, 0.9f, 2.5f).rev (0.6f, 0.95f);
    });
    add (CPAD, "DRONE GRAVE", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).tune (1, -12).uni (1, 4, 0.15f, 1.0f).osc (2, BASICO, SIN, 0.5f).tune (2, -24)
         .f1 (LP24, 300, 0.3f).lfo (1, L_SMOOTH, 0.07f, 0.6f, 0, true).m (sLfo1, "f1_cut", 0.15f)
         .amp (2.0f, 1.0f, 1.0f, 3.0f).rev (0.4f, 0.9f);
    });

    // =====================================================================================
    // VOCES Y COROS
    // =====================================================================================
    add (CVOX, "CORO AAH", [] (P& p) {
        p.osc (1, CORO, 0.1f, 0.6f).uni (1, 5, 0.22f, 1.0f).f1 (LP24, 4500, 0.1f)
         .lfo (1, L_SIN, 5.0f, 0.1f, 0.6f, true).m (sLfo1, "o1_fine", ct (8)).amp (0.3f, 0.6f, 0.9f, 0.8f).rev (0.45f, 0.85f);
    });
    add (CVOX, "CORO OOH", [] (P& p) {
        p.osc (1, CORO, 0.9f, 0.6f).uni (1, 5, 0.2f, 1.0f).f1 (LP24, 3000, 0.1f).amp (0.35f, 0.6f, 0.9f, 0.9f).rev (0.45f, 0.85f);
    });
    add (CVOX, "VOX CHOP RÍTMICO", [] (P& p) {
        p.osc (1, VOCAL, 0.0f, 0.65f).lfoSync (1, L_SH, S_16).m (sLfo1, "o1_pos", 0.8f).f1 (LP24, 6000)
         .amp (0.001f, 0.12f, 0.0f, 0.08f).dly (D_8D, 0.2f, 0.3f).rev (0.18f);
    });
    add (CVOX, "VOX FORMANTE A-E-I-O-U", [] (P& p) {
        p.osc (1, VOCAL, 0.0f, 0.6f).uni (1, 2, 0.1f).mono (0.1f).lfoSync (1, L_UP, S_1BAR, false).m (sLfo1, "o1_pos", 0.5f)
         .m (sModW, "o1_pos", 0.5f).f1 (LP24, 6000).amp (0.01f, 0.3f, 0.9f, 0.2f).rev (0.2f);
    });
    add (CVOX, "VOX TALKBOX", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.4f).osc (2, VOCAL, 0.3f, 0.5f).mono (0.08f).f1 (BP, 1200, 0.45f, 0.2f)
         .lfo (1, L_SMOOTH, 1.5f, 0.4f).m (sLfo1, "f1_cut", 0.15f).m (sLfo1, "o2_pos", 0.4f)
         .amp (0.005f, 0.3f, 0.9f, 0.15f).rev (0.15f);
    });
    add (CVOX, "VOX FANTASMA", [] (P& p) {
        p.osc (1, VOCAL, 0.6f, 0.5f).uni (1, 4, 0.3f, 1.0f).f1 (HP, 500).lfo (1, L_SMOOTH, 0.2f, 0.6f, 0, true).m (sLfo1, "o1_pos", 0.4f)
         .amp (0.8f, 1.0f, 0.8f, 2.0f).dly (D_4T, 0.3f, 0.55f).rev (0.6f, 0.95f);
    });
    add (CVOX, "VOX CORTADO DEMBOW", [] (P& p) {
        p.osc (1, CORO, 0.3f, 0.6f).uni (1, 3, 0.15f).f1 (LP24, 5000).amp (0.01f, 0.3f, 0.9f, 0.2f).dem (0.9f).rev (0.25f);
    });
    add (CVOX, "VOX PITCH UP", [] (P& p) {
        p.osc (1, VOCAL, 0.2f, 0.6f).tune (1, 12).env (3, 0.001f, 0.06f, 0.0f, 0.05f).m (sEnv3, "o1_semi", st (-5))
         .lfo (1, L_TRI, 2.0f).m (sLfo1, "o1_pos", 0.3f).amp (0.001f, 0.25f, 0.6f, 0.15f).dly (D_8, 0.2f).rev (0.2f);
    });

    // =====================================================================================
    // ARPS Y SECUENCIAS — rítmica sincronizada al tempo del host
    // =====================================================================================
    add (CARP, "ARP ARRIBA 1/16", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).uni (1, 3, 0.15f).f1 (LP24, 2600, 0.2f).env (2, 0.001f, 0.18f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.15f)
         .arp (A_UP, R_16, 2, 0.5f).amp (0.002f, 0.25f, 0.5f, 0.12f).dly (D_8D, 0.2f, 0.35f).rev (0.2f);
    });
    add (CARP, "ARP TRESILLO 3+3+2", [] (P& p) {
        p.osc (1, PWM, 0.3f, 0.45f).f1 (LP24, 2200, 0.25f).lfoSync (2, L_TRI, S_2BAR).m (sLfo2, "f1_cut", 0.15f)
         .arp (A_UP, R_16, 2, 0.7f, RY_TRESILLO).amp (0.002f, 0.3f, 0.6f, 0.15f).dly (D_8D, 0.2f).rev (0.2f);
    });
    add (CARP, "ARP DEMBOW", [] (P& p) {
        p.osc (1, MARIMBA, 0.35f, 0.6f).osc (2, BASICO, SIN, 0.3f).tune (2, 12).f1 (LP24, 3500, 0.1f)
         .arp (A_UPDOWN, R_16, 2, 0.5f, RY_DEMBOW).amp (0.001f, 0.35f, 0.0f, 0.2f).dly (D_8D, 0.18f, 0.3f).rev (0.2f);
    });
    add (CARP, "ARP CONTRATIEMPO", [] (P& p) {
        p.osc (1, PIANO, 0.3f, 0.6f).f1 (LP24, 4000, 0.05f)
         .arp (A_ACORDE, R_16, 1, 0.45f, RY_CONTRA).amp (0.002f, 0.4f, 0.3f, 0.15f).rev (0.18f);
    });
    add (CARP, "ARP ABAJO SWING 1/8", [] (P& p) {
        p.osc (1, KALIMBA, 0.4f, 0.65f).f1 (LP24, 5000, 0.05f)
         .arp (A_DOWN, R_8, 2, 0.6f, RY_RECTO, 0.18f).amp (0.001f, 0.6f, 0.0f, 0.3f).dly (D_8D, 0.22f, 0.4f).rev (0.25f);
    });
    add (CARP, "SECUENCIA FILTRO 1/8", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.55f).f1 (LP24, 400, 0.55f).lfoSync (1, L_DOWN, S_8).m (sLfo1, "f1_cut", 0.4f)
         .arp (A_UPDOWN, R_8, 2, 0.8f).amp (0.005f, 0.3f, 0.9f, 0.2f).dly (D_8D, 0.22f, 0.4f).rev (0.18f);
    });
    add (CARP, "SECUENCIA S&H", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.5f).f1 (LP24, 1200, 0.5f).lfoSync (1, L_SH, S_16).m (sLfo1, "f1_cut", 0.3f)
         .arp (A_RAND, R_16, 2, 0.5f).amp (0.003f, 0.3f, 0.6f, 0.15f).dly (D_8D, 0.25f, 0.45f).rev (0.2f);
    });
    add (CARP, "PULSO TRANCE", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).uni (1, 6, 0.3f, 1.0f).f1 (LP24, 3000, 0.15f)
         .arp (A_ACORDE, R_16, 1, 0.4f).amp (0.003f, 0.3f, 0.8f, 0.1f).rev (0.3f, 0.7f);
    });
    add (CARP, "CHORDS DEMBOW", [] (P& p) {
        p.osc (1, SIERRA, 0.45f, 0.5f).uni (1, 4, 0.2f, 1.0f).osc (2, BASICO, SQR, 0.3f).tune (2, 12)
         .f1 (LP24, 1800, 0.15f).arp (A_ACORDE, R_16, 1, 0.55f, RY_DEMBOW).amp (0.003f, 0.4f, 0.7f, 0.15f).dem (0.5f).rev (0.2f);
    });
    add (CARP, "BURBUJAS 1/32", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.55f).tune (1, 12).arp (A_RAND, R_32, 3, 0.4f)
         .amp (0.001f, 0.15f, 0.3f, 0.08f).dly (D_8D, 0.25f, 0.4f).rev (0.25f);
    });
    add (CARP, "MARIMBA ROLL", [] (P& p) {
        p.osc (1, MARIMBA, 0.3f, 0.6f).arp (A_UPDOWN, R_16, 2, 0.6f)
         .amp (0.001f, 0.4f, 0.0f, 0.25f).rev (0.2f);
    });
    add (CARP, "SECUENCIA DIGITAL 8 BIT", [] (P& p) {
        p.osc (1, CHIP, 0.2f, 0.45f).arp (A_UP, R_32, 1, 0.5f).f1off().amp (0.001f, 0.3f, 0.9f, 0.05f).rev (0.12f);
    });
    add (CARP, "WOBBLE ACORDES", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).uni (1, 4, 0.2f).f1 (LP24, 700, 0.4f)
         .lfoSync (1, L_SIN, S_8T).m (sLfo1, "f1_cut", 0.3f).amp (0.005f, 0.3f, 0.9f, 0.25f).rev (0.2f);
    });

    // =====================================================================================
    // FX Y TRANSICIONES — sirenas, lasers, subidas, caídas, impactos, disparos
    // =====================================================================================
    add (CFX, "SIRENA DE PATRULLA", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.4f).osc (2, BASICO, SQR, 0.3f).tune (2, 12).mono()
         .lfo (1, L_TRI, 0.6f).m (sLfo1, "o1_semi", st (7)).m (sLfo1, "o2_semi", st (7))
         .f1 (LP24, 3000, 0.2f).amp (0.05f, 0.3f, 1.0f, 0.4f).dly (D_8D, 0.2f, 0.4f).rev (0.3f, 0.7f);
    });
    add (CFX, "SIRENA DANCEHALL", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.6f).tune (1, 12).mono().lfo (1, L_UP, 2.5f).m (sLfo1, "o1_semi", st (12))
         .lfo (2, L_SIN, 0.2f).m (sLfo2, "l1_rate", 0.2f).amp (0.02f, 0.3f, 1.0f, 0.5f).dly (D_8, 0.3f, 0.5f).rev (0.35f, 0.75f);
    });
    add (CFX, "LASER PEW", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.5f).tune (1, 24).env (3, 0.001f, 0.18f, 0.0f, 0.1f).m (sEnv3, "o1_semi", st (36))
         .amp (0.001f, 0.25f, 0.0f, 0.15f).f1off().dly (D_16, 0.3f, 0.5f).rev (0.2f);
    });
    add (CFX, "LASER ZAP DESCENDENTE", [] (P& p) {
        p.osc (1, FMMET, 0.6f, 0.5f).tune (1, 12).env (3, 0.001f, 0.4f, 0.0f, 0.2f).m (sEnv3, "o1_semi", st (48))
         .amp (0.001f, 0.5f, 0.0f, 0.3f).dly (D_8D, 0.25f, 0.45f).rev (0.25f);
    });
    add (CFX, "SUBIDA RUIDO 4 COMPASES", [] (P& p) {
        p.off (1).noise (0.75f, 0, F1).f1 (BP, 1500, 0.4f).lfoSync (1, L_UP, S_4BAR, false).m (sLfo1, "f1_cut", 0.45f)
         .m (sLfo1, "smp_lvl", 0.25f).amp (0.3f, 1.0f, 1.0f, 1.0f).rev (0.4f, 0.85f);
    });
    add (CFX, "SUBIDA TONAL", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 7, 0.35f, 1.0f).noise (0.2f, 0, F1).f1 (LP24, 1500, 0.3f)
         .lfoSync (1, L_UP, S_2BAR, false).m (sLfo1, "o1_semi", st (12)).m (sLfo1, "f1_cut", 0.35f)
         .amp (0.25f, 1.0f, 1.0f, 0.5f).rev (0.35f, 0.8f);
    });
    add (CFX, "BAJADA DOWNLIFTER", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.45f).uni (1, 5, 0.3f, 1.0f).noise (0.3f, 0, F1).f1 (LP24, 6000, 0.2f)
         .env (2, 0.001f, 2.5f, 0.0f, 1.0f).m (sEnv2, "o1_semi", st (24))
         .lfoSync (1, L_DOWN, S_2BAR, false).m (sLfo1, "f1_cut", 0.35f).amp (0.001f, 2.5f, 0.0f, 1.0f).rev (0.45f, 0.85f);
    });
    add (CFX, "IMPACTO CON SUB", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.8f).tune (1, -12).noise (0.15f, 0, F1).f1 (LP24, 2500, 0.1f)
         .env (3, 0.001f, 0.25f, 0.0f, 0.2f).m (sEnv3, "o1_semi", st (12)).env (2, 0.001f, 0.15f, 0.0f, 0.1f).m (sEnv2, "smp_lvl", 0.5f)
         .amp (0.001f, 2.5f, 0.0f, 1.5f).rev (0.45f, 0.95f, 0.6f);
    });
    add (CFX, "DISPARO", [] (P& p) {
        p.off (1).noise (0.9f, 0, F1).f1 (LP24, 3500, 0.2f).env (2, 0.001f, 0.12f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.25f)
         .amp (0.001f, 0.18f, 0.0f, 0.15f).dist (DURO, 0.6f).rev (0.4f, 0.9f, 0.7f);
    });
    add (CFX, "RÁFAGA METRALLETA", [] (P& p) {
        p.off (1).noise (0.9f, 0, F1).f1 (BP, 1800, 0.25f).lfoSync (1, L_SQR, S_32).m (sLfo1, "smp_lvl", 0.45f)
         .lfo (2, L_SIN, 3.0f).m (sLfo2, "smp_pan", 0.8f).amp (0.001f, 0.3f, 1.0f, 0.1f).dist (DURO, 0.5f).rev (0.3f, 0.8f, 0.7f);
    });
    add (CFX, "EXPLOSIÓN", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.5f).tune (1, -24).noise (0.5f, 1, F1).f1 (LP24, 1200, 0.2f)
         .env (2, 0.001f, 1.5f, 0.0f, 1.0f).m (sEnv2, "f1_cut", 0.3f).env (3, 0.001f, 0.4f, 0.0f, 0.3f).m (sEnv3, "o1_semi", st (12))
         .amp (0.001f, 3.0f, 0.0f, 2.0f).dist (SUAVE, 0.5f).rev (0.5f, 0.95f, 0.7f);
    });
    add (CFX, "BOCINA AIR HORN", [] (P& p) {
        p.osc (1, METALES, 0.8f, 0.45f).uni (1, 4, 0.2f).osc (2, BASICO, SAW, 0.4f).tune (2, 0, 30).osc (3, BASICO, SAW, 0.35f).tune (3, 12, -20)
         .mono().env (3, 0.001f, 0.3f, 0.0f, 0.2f).m (sEnv3, "o1_semi", st (-1))
         .f1 (BP, 1600, 0.25f, 0.4f).amp (0.005f, 0.4f, 0.9f, 0.2f).dist (DURO, 0.5f, 0.7f).dly (D_8, 0.25f, 0.45f).rev (0.25f);
    });
    add (CFX, "BARRIDO DE RUIDO", [] (P& p) {
        p.off (1).noise (0.6f, 0, F1).f1 (BP, 800, 0.5f).lfo (1, L_TRI, 0.25f).m (sLfo1, "f1_cut", 0.45f)
         .m (sLfo1, "smp_pan", 0.6f).amp (0.5f, 1.0f, 1.0f, 1.0f).fla (0.4f).rev (0.35f, 0.8f);
    });
    add (CFX, "CINTA QUE SE FRENA", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.5f).uni (1, 3, 0.15f).env (2, 0.001f, 1.2f, 0.0f, 0.5f).m (sEnv2, "o1_semi", st (24))
         .tune (1, -24).f1 (LP24, 2000, 0.1f).m (sEnv2, "f1_cut", 0.3f).amp (0.001f, 1.2f, 0.0f, 0.3f).rev (0.15f);
    });
    add (CFX, "VINILO SCRATCH", [] (P& p) {
        p.osc (1, VOCAL, 0.4f, 0.5f).noise (0.25f, 0, F1).f1 (BP, 1500, 0.3f).lfo (1, L_TRI, 6.0f).m (sLfo1, "o1_semi", st (14))
         .m (sLfo1, "f1_cut", 0.2f).amp (0.001f, 0.2f, 0.8f, 0.05f).rev (0.1f);
    });
    add (CFX, "TAG DE PRODUCTOR", [] (P& p) {
        p.osc (1, VOCAL, 0.2f, 0.55f).uni (1, 3, 0.2f).lfo (1, L_DOWN, 3.0f).m (sLfo1, "o1_pos", 0.6f)
         .amp (0.001f, 0.6f, 0.0f, 0.4f).dly (D_8D, 0.4f, 0.6f).rev (0.4f, 0.85f);
    });
    add (CFX, "ALARMA ROBÓTICA", [] (P& p) {
        p.osc (1, DIGI, 0.8f, 0.45f).mono().lfo (1, L_SQR, 4.0f).m (sLfo1, "o1_semi", st (5))
         .f1 (LP24, 3000, 0.4f).amp (0.005f, 0.3f, 1.0f, 0.2f).dist (CRUSH, 0.4f, 0.6f).rev (0.2f);
    });
    add (CFX, "OVNI", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.55f).tune (1, 12).lfo (1, L_SIN, 7.0f).m (sLfo1, "o1_semi", st (3))
         .lfo (2, L_SMOOTH, 0.3f, 0.5f).m (sLfo2, "l1_rate", 0.4f).amp (0.3f, 1.0f, 1.0f, 1.0f).fla (0.4f).rev (0.4f, 0.85f);
    });

    // =====================================================================================
    // PERCUSIÓN SINTÉTICA — para completar el dembow sin muestras
    // =====================================================================================
    add (CPERC, "BOMBO 808 BOOM", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.95f).tune (1, -24).env (3, 0.001f, 0.05f, 0.0f, 0.05f).m (sEnv3, "o1_semi", st (24))
         .amp (0.001f, 0.8f, 0.0f, 0.3f).f1off().dist (SUAVE, 0.25f, 0.5f).rev (0).noStd();
    });
    add (CPERC, "BOMBO DEMBOW SECO", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.95f).tune (1, -24).env (3, 0.001f, 0.03f, 0.0f, 0.03f).m (sEnv3, "o1_semi", st (30))
         .noise (0.0f, 0, F1).env (2, 0.001f, 0.008f, 0.0f, 0.01f).m (sEnv2, "smp_lvl", 0.35f).f1 (LP24, 5000)
         .amp (0.001f, 0.25f, 0.0f, 0.1f).comp (-20, 6, 4).rev (0).noStd();
    });
    add (CPERC, "CAJA DEMBOW", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.5f).tune (1, 7).noise (0.7f, 0, F1).f1 (HP, 900, 0.1f)
         .env (3, 0.001f, 0.03f, 0.0f, 0.03f).m (sEnv3, "o1_semi", st (8)).amp (0.001f, 0.18f, 0.0f, 0.12f).rev (0.15f, 0.4f).noStd();
    });
    add (CPERC, "CLAP SINTÉTICO", [] (P& p) {
        p.off (1).noise (1.0f, 0, F1).f1 (BP, 1300, 0.15f).lfo (1, L_SQR, 90.0f).m (sLfo1, "smp_lvl", 0.3f).eq (0, 6, 0)
         .amp (0.001f, 0.22f, 0.0f, 0.18f).comp (-30, 8, 14).rev (0.2f, 0.45f).noStd();
    });
    add (CPERC, "RIMSHOT MADERA", [] (P& p) {
        p.osc (1, BASICO, TRI, 1.0f).tune (1, 19).noise (0.4f, 0, F1).f1 (BP, 1800, 0.2f).eq (0, 6, 0)
         .amp (0.001f, 0.06f, 0.0f, 0.05f).rev (0.12f, 0.35f).noStd();
    });
    add (CPERC, "HI-HAT CERRADO", [] (P& p) {
        p.off (1).noise (1.0f, 0, F1).f1 (HP, 7000, 0.1f).amp (0.001f, 0.05f, 0.0f, 0.04f).eq (0, 0, 9).rev (0).noStd();
    });
    add (CPERC, "HI-HAT ABIERTO", [] (P& p) {
        p.off (1).noise (1.0f, 0, F1).f1 (HP, 6500, 0.1f).amp (0.001f, 0.35f, 0.0f, 0.3f).eq (0, 0, 6).rev (0.1f).noStd();
    });
    add (CPERC, "TICK CUADRADO", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.9f).tune (1, 36).amp (0.001f, 0.03f, 0.0f, 0.02f).f1 (HP, 1500).eq (0, 4, 0).rev (0).noStd();
    });
    add (CPERC, "TIMBAL AGUDO", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.7f).tune (1, 12).noise (0.15f, 0, F1).env (3, 0.001f, 0.04f, 0.0f, 0.04f)
         .m (sEnv3, "o1_semi", st (5)).f1 (BP, 1200, 0.2f).f1off().amp (0.001f, 0.3f, 0.0f, 0.2f).rev (0.15f, 0.4f).noStd();
    });
    add (CPERC, "TIMBAL GRAVE", [] (P& p) {
        p.osc (1, BASICO, TRI, 0.75f).noise (0.12f, 0, F1).env (3, 0.001f, 0.05f, 0.0f, 0.05f).m (sEnv3, "o1_semi", st (6))
         .f1off().amp (0.001f, 0.4f, 0.0f, 0.25f).rev (0.15f, 0.4f).noStd();
    });
    add (CPERC, "CONGA SINTE", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.8f).tune (1, 5).env (3, 0.001f, 0.02f, 0.0f, 0.02f).m (sEnv3, "o1_semi", st (9))
         .amp (0.001f, 0.22f, 0.0f, 0.15f).f1off().rev (0.12f).noStd();
    });
    add (CPERC, "CENCERRO", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.4f).tune (1, 24).osc (2, BASICO, SQR, 0.35f).tune (2, 31).f1 (BP, 2500, 0.3f)
         .amp (0.001f, 0.25f, 0.0f, 0.2f).rev (0.12f).noStd();
    });
    add (CPERC, "GÜIRO / SHAKER", [] (P& p) {
        p.off (1).noise (1.0f, 0, F1).f1 (BP, 5000, 0.15f).lfo (1, L_SQR, 35.0f).m (sLfo1, "smp_lvl", 0.3f).eq (0, 0, 6)
         .amp (0.02f, 0.15f, 0.0f, 0.1f).rev (0.1f).noStd();
    });
    add (CPERC, "TOM ELECTRÓNICO", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.85f).env (3, 0.001f, 0.15f, 0.0f, 0.1f).m (sEnv3, "o1_semi", st (12))
         .amp (0.001f, 0.5f, 0.0f, 0.3f).f1off().rev (0.2f).noStd();
    });

    // =====================================================================================
    // ICÓNICOS — timbres que evocan sonidos firma de la historia del género (recreados desde cero:
    // mismo carácter, nunca la melodía ni el audio original)
    // =====================================================================================
    // lead de sinte cuadrado con portamento, el sonido de los primeros 2000
    add (CICON, "LEAD CUADRADO 2004", [] (P& p) {
        p.osc (1, PWM, 0.35f, 0.6f).osc (2, BASICO, SAW, 0.35f).tune (2, 12, 6).uni (2, 2, 0.12f).mono (0.06f)
         .f1 (LP24, 3800, 0.25f, 0.15f, 0.3f).amp (0.002f, 0.3f, 0.8f, 0.15f)
         .lfo (1, L_SIN, 5.5f, 0.0f, 0.35f).m (sLfo1, "o1_fine", ct (18)).m (sLfo1, "o2_fine", ct (18))
         .env (2, 0.001f, 0.25f, 0.2f, 0.2f).m (sEnv2, "f1_cut", 0.15f).dly (D_8D, 0.18f, 0.3f).rev (0.12f, 0.4f);
    });
    // el timbal agudo con caída de afinación del riddim de dembow de los 90
    add (CICON, "TIMBAL DEL RIDDIM 90S", [] (P& p) {
        p.hit (S_TIMBAL_ALTO, 0.9f, 0.6f, 2.0f).env (3, 0.001f, 0.08f, 0.0f, 0.08f).dist (SUAVE, 0.3f, 0.5f).rev (0.18f, 0.35f).noStd();
    });
    // la caja crujiente y corta del pounder
    add (CICON, "CAJA POUNDER CLÁSICA", [] (P& p) {
        p.hit (S_CAJA_POUNDER, 0.9f, 0.4f).comp (-22, 5, 7).eq (1, 2, 4).rev (0.12f, 0.3f).noStd();
    });
    // cuatro boricua brillante, el color de los éxitos pop-reggaetón de 2017
    add (CICON, "CUATRO BORICUA POP", [] (P& p) {
        p.off (1).sample (S_CUATRO, 0.85f).f1 (LP24, 12000, 0.05f).amp (0.001f, 2.5f, 0.0f, 0.5f).vel (0.6f)
         .cho (0.25f, 0.4f, 0.3f).rev (0.2f, 0.45f).eq (0, 1, 2);
    });
    // voz femenina pitcheada como lead melódico (hook de voz de 2017)
    add (CICON, "VOZ PITCHEADA HOOK", [] (P& p) {
        p.off (1).sample (S_HOOK, 0.85f, F1, true).mono (0.03f).f1 (LP24, 9000, 0.1f)
         .amp (0.001f, 0.7f, 0.0f, 0.12f).dist (SUAVE, 0.25f, 0.4f).dly (D_8, 0.2f, 0.3f).rev (0.15f, 0.4f);
    });
    // metales del mambo-dembow: stab de trompetas con caída
    add (CICON, "METALES MAMBO 2022", [] (P& p) {
        p.off (1).sample (S_METALES, 0.85f).f1 (LP24, 11000, 0.05f).amp (0.001f, 0.8f, 0.0f, 0.15f).poly (8)
         .comp (-20, 4, 5).eq (1, 3, 2).rev (0.12f, 0.35f);
    });
    add (CICON, "PIANO MONTUNO SALSERO", [] (P& p) {
        p.off (1).sample (S_PIANO, 0.85f).f1 (LP24, 12000, 0.05f).amp (0.001f, 3.0f, 0.0f, 0.3f).vel (0.8f)
         .comp (-18, 3, 4).eq (0, 2, 3).rev (0.15f, 0.4f);
    });
    add (CICON, "TRES TUMBAO CUBANO", [] (P& p) {
        p.off (1).sample (S_TRES, 0.85f).f1 (LP24, 10000, 0.05f).amp (0.001f, 2.2f, 0.0f, 0.3f).rev (0.15f, 0.4f);
    });
    // guitarra de nylon con chorus de las baladas de reggaetón romántico (2005-2008)
    add (CICON, "GUITARRA ROMÁNTICA 2005", [] (P& p) {
        p.off (1).sample (S_NYLON, 0.85f).f1 (LP24, 7000, 0.05f).amp (0.001f, 3.0f, 0.0f, 0.5f)
         .cho (0.35f, 0.3f, 0.45f).dly (D_8D, 0.12f, 0.25f).rev (0.25f, 0.55f);
    });
    // orquesta hit dramático de mediados de los 2000
    add (CICON, "ORQUESTA HIT 2006", [] (P& p) {
        p.off (1).sample (S_ORQUESTA, 0.85f).f1 (LP24, 12000, 0.05f).amp (0.001f, 1.4f, 0.0f, 0.3f).poly (4)
         .comp (-18, 4, 4).rev (0.25f, 0.6f);
    });
    add (CICON, "SIRENA DE DISCOTECA", [] (P& p) {
        p.off (1).sample (S_SIRENA, 0.8f, F1, true, true).f1 (LP24, 9000, 0.1f).amp (0.01f, 0.5f, 1.0f, 0.4f)
         .dly (D_8D, 0.3f, 0.45f).rev (0.2f, 0.6f).noStd();
    });
    add (CICON, "BOCINA DE PARTY", [] (P& p) {
        p.hit (S_BOCINA, 0.85f, 0.25f).dly (D_8, 0.25f, 0.35f).rev (0.15f, 0.5f).noStd();
    });
    // pluck oscuro y vidrioso del neoperreo moderno: sinte + kalimba sampleada
    add (CICON, "PLUCK OSCURO NEOPERREO", [] (P& p) {
        p.osc (1, GLASS, 0.3f, 0.45f).sample (S_KALIMBA, 0.5f).f1 (LP24, 2400, 0.3f, 0.1f, 0.4f)
         .amp (0.001f, 0.9f, 0.0f, 0.5f).env (2, 0.001f, 0.35f, 0.0f, 0.3f).m (sEnv2, "f1_cut", 0.3f)
         .dly (D_8D, 0.25f, 0.4f).rev (0.35f, 0.75f, 0.6f).pha (0.15f, 0.1f, 0.3f);
    });
    // campanitas para melodías de trap-etón
    add (CICON, "CAMPANITAS TRAP-ETÓN", [] (P& p) {
        p.osc (1, MARIMBA, 0.8f, 0.35f).tune (1, 12).sample (S_CAMPANA, 0.6f).f1 (LP24, 9000, 0.1f)
         .amp (0.001f, 1.6f, 0.0f, 0.6f).dly (D_4T, 0.2f, 0.35f).rev (0.3f, 0.6f);
    });
    add (CICON, "STEEL DE PLAYA 2018", [] (P& p) {
        p.off (1).sample (S_STEEL, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 1.8f, 0.0f, 0.4f)
         .dly (D_8D, 0.18f, 0.3f).rev (0.2f, 0.45f);
    });
    add (CICON, "MARIMBA TROPICAL POP", [] (P& p) {
        p.off (1).sample (S_MARIMBA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 1.6f, 0.0f, 0.4f)
         .dly (D_8D, 0.15f, 0.3f).rev (0.18f, 0.4f);
    });
    add (CICON, "SAXO DEL MALECÓN", [] (P& p) {
        p.off (1).sample (S_SAXO, 0.85f).mono (0.04f).f1 (LP24, 8000, 0.1f).amp (0.01f, 1.5f, 0.0f, 0.25f)
         .rev (0.25f, 0.5f).dly (D_8D, 0.1f, 0.25f);
    });
    add (CICON, "FLAUTA ANDINA URBANA", [] (P& p) {
        p.off (1).sample (S_FLAUTA, 0.8f, F1, true, true).f1 (LP24, 9000, 0.05f).amp (0.03f, 0.5f, 1.0f, 0.3f)
         .rev (0.3f, 0.6f).dly (D_8D, 0.15f, 0.3f);
    });
    add (CICON, "CORO ÉPICO DE INTRO", [] (P& p) {
        p.osc (1, CUERDAS, 0.5f, 0.35f).uni (1, 4, 0.2f).sample (S_CORO_AH, 0.7f, F1, true, true).f1 (LP24, 6000, 0.1f)
         .amp (0.4f, 1.0f, 1.0f, 1.5f).rev (0.45f, 0.85f).cho (0.2f);
    });
    add (CICON, "HEY! DEL CORILLO", [] (P& p) {
        p.hit (S_HEY, 0.85f, 0.4f).dly (D_8, 0.22f, 0.35f).rev (0.25f, 0.5f).noStd();
    });
    add (CICON, "SCRATCH DE DJ 2003", [] (P& p) {
        p.hit (S_SCRATCH, 0.85f, 0.2f).dist (SUAVE, 0.25f, 0.5f).rev (0.08f, 0.3f).noStd();
    });
    add (CICON, "LÁSER PERREO 2000S", [] (P& p) {
        p.hit (S_LASER, 0.8f, 0.3f).dly (D_8D, 0.3f, 0.45f).rev (0.15f, 0.5f).noStd();
    });
    add (CICON, "TAMBORA DEMBOW DOMINICANO", [] (P& p) {
        p.hit (S_TAMBORA, 0.9f, 0.6f).comp (-20, 4, 4).rev (0.1f, 0.3f).noStd();
    });
    // supersaw de festival del reggaetón-EDM
    add (CICON, "SUPERSAW FESTIVAL PERREO", [] (P& p) {
        p.osc (1, SIERRA, 0.6f, 0.55f).uni (1, 8, 0.45f, 0.95f).osc (2, SIERRA, 0.6f, 0.4f).tune (2, 12).uni (2, 6, 0.4f, 0.9f)
         .osc (3, BASICO, SIN, 0.5f).tune (3, -12).to (3, DIRECTO).f1 (LP24, 6000, 0.15f, 0.1f).amp (0.005f, 0.5f, 0.85f, 0.35f)
         .env (2, 0.001f, 0.5f, 0.3f, 0.3f).m (sEnv2, "f1_cut", 0.15f).rev (0.3f, 0.7f).dly (D_8D, 0.15f, 0.35f).comp (-16, 3, 3);
    });
    add (CICON, "RHODES CHILL 2020", [] (P& p) {
        p.off (1).sample (S_RHODES, 0.85f).f1 (LP24, 5000, 0.1f).amp (0.001f, 3.0f, 0.0f, 0.5f)
         .lfo (1, L_SIN, 4.5f, 0.0f, 0.0f, true).m (sLfo1, "smp_pan", 0.35f).cho (0.2f).rev (0.25f, 0.55f);
    });
    // piano de tabla + crujido de vinilo: nostalgia old school
    add (CICON, "PIANO VINILO NOSTALGIA", [] (P& p) {
        p.osc (1, PIANO, 0.5f, 0.55f).sample (S_VINILO, 0.35f, DIRECTO, false, true).f1 (LP12, 3500, 0.1f)
         .amp (0.002f, 2.0f, 0.3f, 0.6f).cho (0.15f, 0.2f, 0.3f).rev (0.2f, 0.5f).eq (0, 2, -3);
    });
    add (CICON, "SILBATO DEL PERREO", [] (P& p) {
        p.hit (S_SILBATO, 0.8f, 0.2f).rev (0.15f, 0.5f).noStd();
    });

    // =====================================================================================
    // CHOPS VOCALES — voces sintetizadas por Reggaelux, libres de derechos
    // =====================================================================================
    add (CCHOP, "HEY! SECO", [] (P& p) { p.hit (S_HEY, 0.85f, 0.3f).comp (-20, 4, 4).rev (0.06f, 0.3f).noStd(); });
    add (CCHOP, "HEY! CON ECO", [] (P& p) { p.hit (S_HEY, 0.8f, 0.4f).dly (D_8D, 0.35f, 0.5f).rev (0.3f, 0.6f).noStd(); });
    add (CCHOP, "OYE PERREO", [] (P& p) { p.hit (S_OYE, 0.85f, 0.4f).dist (SUAVE, 0.3f, 0.4f).dly (D_8, 0.2f, 0.3f).rev (0.15f, 0.45f).noStd(); });
    add (CCHOP, "YEAH TRAP", [] (P& p) { p.hit (S_YEAH, 0.85f, 0.4f, -2.0f).dly (D_4T, 0.25f, 0.35f).rev (0.2f, 0.5f).noStd(); });
    add (CCHOP, "EY CORTO", [] (P& p) { p.hit (S_EY, 0.85f, 0.25f).rev (0.12f, 0.35f).noStd(); });
    add (CCHOP, "UH! GRAVE", [] (P& p) { p.hit (S_UH, 0.9f, 0.25f, -3.0f).dist (SUAVE, 0.35f, 0.5f).rev (0.08f, 0.3f).noStd(); });
    add (CCHOP, "CHOP AH MELÓDICO", [] (P& p) {
        p.off (1).sample (S_CHOP_AH, 0.85f).f1 (LP24, 9000, 0.1f).amp (0.002f, 0.6f, 0.0f, 0.12f).poly (6)
         .dly (D_8D, 0.2f, 0.35f).rev (0.25f, 0.55f);
    });
    add (CCHOP, "CHOP OH STUTTER", [] (P& p) {
        p.off (1).sample (S_CHOP_OH, 0.85f).f1 (LP24, 8000, 0.1f).amp (0.002f, 0.6f, 0.0f, 0.1f)
         .lfoSync (1, L_SQR, S_16, true).m (sLfo1, "smp_lvl", -0.85f).rev (0.2f, 0.5f).noStd();
    });
    add (CCHOP, "HOOK AY-YE LEGATO", [] (P& p) {
        p.off (1).sample (S_HOOK, 0.85f).mono (0.08f, true).f1 (LP24, 10000, 0.1f).amp (0.002f, 0.7f, 0.0f, 0.15f)
         .fla (0.15f, 0.2f, 0.4f).dly (D_8D, 0.22f, 0.35f).rev (0.2f, 0.5f);
    });
    add (CCHOP, "CORO AAH PAD", [] (P& p) {
        p.off (1).sample (S_CORO_AH, 0.85f, F1, true, true).f1 (LP24, 7000, 0.1f).amp (0.35f, 1.0f, 1.0f, 1.2f)
         .rev (0.4f, 0.8f).cho (0.15f);
    });
    add (CCHOP, "CORO OOH ANGELICAL", [] (P& p) {
        p.off (1).sample (S_CORO_OO, 0.85f, F1, true, true).f1 (LP24, 6000, 0.1f).amp (0.5f, 1.0f, 1.0f, 1.8f)
         .rev (0.5f, 0.9f, 0.6f).dly (D_4, 0.15f, 0.4f);
    });
    add (CCHOP, "VOZ FEMENINA SOLO", [] (P& p) {
        p.off (1).sample (S_VOZ_FEM, 0.85f, F1, true, true).mono (0.06f, true).f1 (LP24, 9000, 0.1f)
         .amp (0.08f, 1.0f, 1.0f, 0.5f).rev (0.3f, 0.6f).dly (D_8D, 0.15f, 0.3f);
    });
    add (CCHOP, "SUSPIRO ATMOSFÉRICO", [] (P& p) {
        p.off (1).sample (S_SUSPIRO, 1.0f, F1, true, false, 12.0f).f1 (LP24, 8000, 0.1f).amp (0.05f, 1.2f, 0.0f, 0.8f).rev (0.55f, 0.9f).dly (D_4, 0.2f, 0.5f);
    });
    // la voz como oscilador: chop + sierra suave detrás
    add (CCHOP, "VOZ + SINTE HÍBRIDO", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.25f).uni (1, 3, 0.15f).osc (2, VOCAL, 0.4f, 0.3f).sample (S_CHOP_AH, 0.7f)
         .f1 (LP24, 4500, 0.2f, 0.1f, 0.3f).amp (0.005f, 0.6f, 0.6f, 0.25f).rev (0.25f, 0.55f).cho (0.2f);
    });

    // =====================================================================================
    // INSTRUMENTOS LATINOS — modelados físicos: tocables en todo el teclado
    // =====================================================================================
    add (CINST, "GUITARRA NYLON", [] (P& p) { p.off (1).sample (S_NYLON, 0.85f).f1 (LP24, 8000, 0.05f).amp (0.001f, 3.0f, 0.0f, 0.4f).rev (0.18f, 0.45f); });
    add (CINST, "CUATRO", [] (P& p) { p.off (1).sample (S_CUATRO, 0.85f).f1 (LP24, 12000, 0.05f).amp (0.001f, 2.5f, 0.0f, 0.4f).rev (0.15f, 0.4f); });
    add (CINST, "TRES CUBANO", [] (P& p) { p.off (1).sample (S_TRES, 0.85f).f1 (LP24, 10000, 0.05f).amp (0.001f, 2.4f, 0.0f, 0.4f).rev (0.15f, 0.4f); });
    add (CINST, "ARPA", [] (P& p) { p.off (1).sample (S_ARPA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 4.0f, 0.0f, 0.8f).rev (0.3f, 0.65f); });
    add (CINST, "PIZZICATO", [] (P& p) { p.off (1).sample (S_PIZZ, 0.85f).f1 (LP24, 7000, 0.05f).amp (0.001f, 1.2f, 0.0f, 0.2f).rev (0.2f, 0.5f); });
    add (CINST, "MARIMBA", [] (P& p) { p.off (1).sample (S_MARIMBA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 2.0f, 0.0f, 0.4f).rev (0.15f, 0.4f); });
    add (CINST, "STEEL DRUM", [] (P& p) { p.off (1).sample (S_STEEL, 0.85f).f1 (LP24, 10000, 0.05f).amp (0.001f, 2.2f, 0.0f, 0.4f).rev (0.15f, 0.4f); });
    add (CINST, "KALIMBA", [] (P& p) { p.off (1).sample (S_KALIMBA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 2.0f, 0.0f, 0.5f).rev (0.2f, 0.5f); });
    add (CINST, "PIANO", [] (P& p) { p.off (1).sample (S_PIANO, 0.85f).f1 (LP24, 12000, 0.05f).amp (0.001f, 4.0f, 0.0f, 0.4f).vel (0.85f).rev (0.18f, 0.5f); });
    add (CINST, "RHODES", [] (P& p) { p.off (1).sample (S_RHODES, 0.85f).f1 (LP24, 7000, 0.05f).amp (0.001f, 3.5f, 0.0f, 0.4f).vel (0.85f).rev (0.15f, 0.45f); });
    add (CINST, "CAMPANA DE IGLESIA", [] (P& p) { p.off (1).sample (S_CAMPANA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 5.0f, 0.0f, 1.5f).rev (0.35f, 0.8f); });
    add (CINST, "METALES STAB", [] (P& p) { p.off (1).sample (S_METALES, 0.85f).f1 (LP24, 11000, 0.05f).amp (0.001f, 0.8f, 0.0f, 0.12f).rev (0.12f, 0.35f); });
    add (CINST, "SAXO TENOR", [] (P& p) { p.off (1).sample (S_SAXO, 0.85f).f1 (LP24, 8000, 0.1f).amp (0.01f, 1.6f, 0.0f, 0.2f).rev (0.2f, 0.45f); });
    add (CINST, "FLAUTA DE CAÑA", [] (P& p) { p.off (1).sample (S_FLAUTA, 0.8f, F1, true, true).f1 (LP24, 9000, 0.05f).amp (0.03f, 0.5f, 1.0f, 0.3f).rev (0.25f, 0.55f); });
    add (CINST, "GOTA PLUCK", [] (P& p) { p.off (1).sample (S_GOTA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 0.5f, 0.0f, 0.3f).dly (D_8D, 0.25f, 0.4f).rev (0.3f, 0.6f); });
    // capas: modelo físico + wavetable
    add (CINST, "CUATRO + PAD CÁLIDO", [] (P& p) {
        p.osc (1, CUERDAS, 0.4f, 0.25f).uni (1, 4, 0.2f).sample (S_CUATRO, 0.8f).f1 (LP24, 7000, 0.1f)
         .amp (0.002f, 2.5f, 0.25f, 0.8f).rev (0.3f, 0.6f).cho (0.2f);
    });
    add (CINST, "MARIMBA + SUB", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.5f).tune (1, -12).to (1, DIRECTO).sample (S_MARIMBA, 0.8f).f1 (LP24, 9000, 0.05f)
         .amp (0.001f, 1.2f, 0.0f, 0.3f).rev (0.15f, 0.4f);
    });
    add (CINST, "PIANO + CORO", [] (P& p) {
        p.osc (1, CORO, 0.4f, 0.25f).uni (1, 3, 0.15f).sample (S_PIANO, 0.8f).f1 (LP24, 8000, 0.05f)
         .amp (0.002f, 3.0f, 0.35f, 0.9f).rev (0.35f, 0.7f);
    });
    add (CINST, "ARPA DE SUEÑO (ARP)", [] (P& p) {
        p.off (1).sample (S_ARPA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 2.0f, 0.0f, 0.6f).arp (A_UPDOWN, R_16, 2, 0.5f)
         .dly (D_8D, 0.25f, 0.4f).rev (0.35f, 0.7f);
    });
    add (CINST, "KALIMBA DEMBOW (ARP)", [] (P& p) {
        p.off (1).sample (S_KALIMBA, 0.85f).f1 (LP24, 9000, 0.05f).amp (0.001f, 1.2f, 0.0f, 0.4f).arp (A_UP, R_16, 2, 0.5f, RY_DEMBOW)
         .dly (D_8D, 0.2f, 0.35f).rev (0.25f, 0.55f);
    });

    // =====================================================================================
    // PERCUSIÓN LATINA — golpes sueltos (sin seguir el teclado) y versiones afinables
    // =====================================================================================
    add (CLAT, "TIMBAL", [] (P& p) { p.hit (S_TIMBAL, 0.9f, 0.7f).rev (0.12f, 0.35f).noStd(); });
    add (CLAT, "TIMBAL ALTO", [] (P& p) { p.hit (S_TIMBAL_ALTO, 0.9f, 0.7f).rev (0.12f, 0.35f).noStd(); });
    add (CLAT, "CÁSCARA", [] (P& p) { p.hit (S_CASCARA, 0.9f, 0.2f).rev (0.08f, 0.3f).noStd(); });
    add (CLAT, "CONGA", [] (P& p) { p.hit (S_CONGA, 0.9f, 0.6f).rev (0.1f, 0.35f).noStd(); });
    add (CLAT, "CONGA SLAP", [] (P& p) { p.hit (S_CONGA_SLAP, 0.9f, 0.3f).rev (0.1f, 0.35f).noStd(); });
    add (CLAT, "BONGÓ", [] (P& p) { p.hit (S_BONGO, 0.9f, 0.4f).rev (0.1f, 0.35f).noStd(); });
    add (CLAT, "TAMBORA", [] (P& p) { p.hit (S_TAMBORA, 0.9f, 0.7f).rev (0.08f, 0.3f).noStd(); });
    add (CLAT, "CENCERRO SAMPLEADO", [] (P& p) { p.hit (S_CENCERRO, 0.85f, 0.5f).rev (0.1f, 0.35f).noStd(); });
    add (CLAT, "CLAVE", [] (P& p) { p.hit (S_CLAVE, 0.85f, 0.2f).rev (0.1f, 0.35f).noStd(); });
    add (CLAT, "GÜIRA", [] (P& p) { p.hit (S_GUIRA, 0.8f, 0.25f).rev (0.06f, 0.3f).noStd(); });
    add (CLAT, "MARACA", [] (P& p) { p.hit (S_MARACA, 0.8f, 0.2f).rev (0.06f, 0.3f).noStd(); });
    add (CLAT, "PALMAS", [] (P& p) { p.hit (S_PALMAS, 0.85f, 0.45f).rev (0.15f, 0.4f).noStd(); });
    add (CLAT, "CAJA REGGAETÓN", [] (P& p) { p.hit (S_CAJA, 0.9f, 0.45f).comp (-20, 4, 5).rev (0.12f, 0.35f).noStd(); });
    add (CLAT, "CAJA POUNDER", [] (P& p) { p.hit (S_CAJA_POUNDER, 0.9f, 0.4f).comp (-20, 4, 5).rev (0.1f, 0.3f).noStd(); });
    add (CLAT, "PLATILLO", [] (P& p) { p.hit (S_PLATILLO, 0.8f, 3.0f).noStd(); });
    // afinables: siguen el teclado para tocar melodías de percusión
    add (CLAT, "CONGAS AFINADAS", [] (P& p) {
        p.off (1).sample (S_CONGA, 0.9f, F1, true).f1 (LP24, 19000, 0.0f).amp (0.0005f, 0.01f, 1.0f, 0.6f).rev (0.1f, 0.35f).noStd();
    });
    add (CLAT, "TIMBALES AFINADOS", [] (P& p) {
        p.off (1).sample (S_TIMBAL, 0.9f, F1, true).f1 (LP24, 19000, 0.0f).amp (0.0005f, 0.01f, 1.0f, 0.7f).rev (0.12f, 0.35f).noStd();
    });
    add (CLAT, "GÜIRA EN SEMICORCHEAS (ARP)", [] (P& p) {
        p.hit (S_GUIRA, 0.8f, 0.2f).arp (A_UP, R_16, 1, 0.4f, RY_RECTO, 0.12f).rev (0.05f, 0.3f).noStd();
    });
    add (CLAT, "CENCERRO DEMBOW (ARP)", [] (P& p) {
        p.hit (S_CENCERRO, 0.85f, 0.3f).arp (A_UP, R_16, 1, 0.3f, RY_DEMBOW).rev (0.1f, 0.35f).noStd();
    });

    // =====================================================================================
    // TEXTURAS Y LO-FI — fondos en loop y capas híbridas
    // =====================================================================================
    add (CTEX, "PAD PLAYA AL ATARDECER", [] (P& p) {
        p.osc (1, CUERDAS, 0.35f, 0.45f).uni (1, 6, 0.3f, 0.9f).osc (2, CORO, 0.5f, 0.25f)
         .f1 (LP24, 2500, 0.15f).amp (0.8f, 1.0f, 1.0f, 2.0f).lfo (1, L_SMOOTH, 0.15f, 0.6f).m (sLfo1, "f1_cut", 0.1f)
         .rev (0.45f, 0.85f).cho (0.25f);
    });
    add (CTEX, "RHODES NOCTURNO LO-FI", [] (P& p) {
        p.osc (1, PIANO, 0.3f, 0.5f).f1 (LP12, 2800, 0.1f)
         .amp (0.002f, 2.5f, 0.35f, 0.8f).lfo (1, L_SIN, 4.0f, 0.0f, 0.0f, true).m (sLfo1, "o1_pan", 0.3f).cho (0.2f).rev (0.3f, 0.6f);
    });
    add (CTEX, "LO-FI CINTA VIEJA", [] (P& p) {
        p.osc (1, ORGANO, 0.3f, 0.45f).sample (S_CINTA, 0.25f, DIRECTO, false, true).f1 (LP12, 2200, 0.1f)
         .amp (0.01f, 1.5f, 0.6f, 0.6f).lfo (1, L_SMOOTH, 0.6f, 0.5f, 0.0f, true).m (sLfo1, "o1_fine", ct (12))
         .dist (CRUSH, 0.25f, 0.3f).rev (0.2f, 0.5f);
    });
    add (CTEX, "RADIO PIRATA", [] (P& p) {
        p.osc (1, BASICO, SAW, 0.35f).sample (S_RADIO, 0.5f, F2, false, true).f1 (BP, 1200, 0.3f).f2 (BP, 1500, 0.2f)
         .amp (0.01f, 1.0f, 0.8f, 0.5f).dist (SUAVE, 0.4f, 0.5f).rev (0.15f, 0.4f);
    });

    // =====================================================================================
    // FX SAMPLEADOS — transiciones listas para el drop
    // =====================================================================================
    add (CFX, "SIRENA DUB", [] (P& p) { p.off (1).sample (S_SIRENA, 0.8f, F1, true, true).f1 (LP24, 12000, 0.05f).amp (0.01f, 0.5f, 1.0f, 0.3f).dly (D_8D, 0.25f, 0.45f).noStd(); });
    add (CFX, "BOCINA SAMPLEADA", [] (P& p) { p.hit (S_BOCINA, 0.85f, 0.2f).rev (0.15f, 0.5f).noStd(); });
    add (CFX, "LÁSER", [] (P& p) { p.hit (S_LASER, 0.8f, 0.3f).rev (0.12f, 0.4f).noStd(); });
    add (CFX, "SUBIDA 4 SEGUNDOS", [] (P& p) { p.hit (S_SUBIDA, 0.8f, 0.3f).rev (0.25f, 0.7f).noStd(); });
    add (CFX, "BAJADA", [] (P& p) { p.hit (S_BAJADA, 0.8f, 0.5f).rev (0.25f, 0.7f).noStd(); });
    add (CFX, "IMPACTO DEL DROP", [] (P& p) { p.hit (S_IMPACTO, 0.9f, 3.0f).rev (0.15f, 0.7f).noStd(); });
    add (CFX, "PLATILLO REVERSO", [] (P& p) { p.hit (S_REVERSO, 0.8f, 0.2f).noStd(); });
    add (CFX, "SCRATCH", [] (P& p) { p.hit (S_SCRATCH, 0.85f, 0.2f).noStd(); });
    add (CFX, "SILBATO", [] (P& p) { p.hit (S_SILBATO, 0.8f, 0.2f).rev (0.1f, 0.4f).noStd(); });
    add (CFX, "LÁSER DEMBOW (ARP)", [] (P& p) { p.hit (S_LASER, 0.75f, 0.2f).arp (A_UP, R_8, 1, 0.5f, RY_DEMBOW).dly (D_8D, 0.2f, 0.35f).noStd(); });


    // =====================================================================================
    // WAVETABLES DE SAMPLES — el timbre real convertido en tabla: barre POSICIÓN para recorrer ataque → cola
    // =====================================================================================
    add (CVOX, "VOZ QUE HABLA A-E-I-O-U", [] (P& p) {
        p.osc (1, VOZAEIOU, 0.0f, 0.55f).uni (1, 3, 0.12f).f1 (LP24, 7000, 0.1f).amp (0.01f, 0.5f, 0.9f, 0.3f)
         .lfo (1, L_TRI, 0.4f, 0.0f, 0.0f).m (sLfo1, "o1_pos", 0.9f).cho (0.2f).rev (0.25f, 0.55f);
    });
    add (CVOX, "VOZ FEMENINA MORPH", [] (P& p) {
        p.osc (1, VOZFEM, 0.2f, 0.55f).mono (0.05f, true).f1 (LP24, 8000, 0.1f).amp (0.02f, 0.5f, 0.9f, 0.3f)
         .lfo (1, L_SIN, 5.2f, 0.4f).m (sLfo1, "o1_fine", ct (15)).m (sModW, "o1_pos", 0.8f).dly (D_8D, 0.18f, 0.3f).rev (0.25f, 0.5f);
    });
    add (CCHOP, "CHOP VOCAL SECUENCIADO", [] (P& p) {
        p.osc (1, VOZFEM, 0.0f, 0.55f).f1 (LP24, 9000, 0.1f).amp (0.002f, 0.25f, 0.0f, 0.12f)
         .lfoSync (1, L_UP, S_8, true).m (sLfo1, "o1_pos", 1.0f).arp (A_UP, R_16, 2, 0.6f, RY_DEMBOW).dly (D_8D, 0.2f, 0.35f).rev (0.2f, 0.5f);
    });
    add (CICON, "CUATRO SINTE HÍBRIDO", [] (P& p) {
        p.osc (1, CUATROWT, 0.0f, 0.4f).sample (S_CUATRO, 0.6f).f1 (LP24, 9000, 0.15f).amp (0.001f, 1.6f, 0.0f, 0.4f)
         .env (2, 0.001f, 1.2f, 0.0f, 0.4f).m (sEnv2, "o1_pos", 0.9f).cho (0.2f).rev (0.2f, 0.45f);
    });
    add (CGTR, "NYLON WAVETABLE PAD", [] (P& p) {
        p.osc (1, NYLONWT, 0.3f, 0.45f).uni (1, 4, 0.15f, 0.8f).f1 (LP24, 5000, 0.1f).amp (0.15f, 1.0f, 0.85f, 1.0f)
         .lfo (1, L_SMOOTH, 0.25f, 0.5f).m (sLfo1, "o1_pos", 0.4f).cho (0.25f).rev (0.35f, 0.7f);
    });
    add (CGTR, "TRES SINTÉTICO", [] (P& p) {
        p.osc (1, TRESWT, 0.0f, 0.5f).osc (2, TRESWT, 0.1f, 0.3f).tune (2, 12, 5).f1 (LP24, 7000, 0.15f)
         .amp (0.001f, 1.2f, 0.0f, 0.3f).env (2, 0.001f, 0.9f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 0.9f).m (sEnv2, "o2_pos", 0.8f).rev (0.18f, 0.4f);
    });
    add (CKEY, "RHODES WAVETABLE", [] (P& p) {
        p.osc (1, RHODESWT, 0.0f, 0.55f).f1 (LP24, 6000, 0.1f).amp (0.002f, 2.5f, 0.2f, 0.5f).vel (0.8f)
         .env (2, 0.001f, 1.5f, 0.0f, 0.5f).m (sEnv2, "o1_pos", 0.9f).m (sVel, "o1_pos", -0.3f)
         .lfo (1, L_SIN, 4.5f, 0.0f, 0.0f, true).m (sLfo1, "o1_pan", 0.3f).cho (0.15f).rev (0.2f, 0.5f);
    });
    add (CBRS, "BRASS STAB WAVETABLE", [] (P& p) {
        p.osc (1, BRASSWT, 0.0f, 0.5f).uni (1, 4, 0.12f, 0.7f).f1 (LP24, 9000, 0.1f).amp (0.005f, 0.6f, 0.0f, 0.15f).poly (8)
         .env (2, 0.001f, 0.5f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 1.0f).comp (-20, 4, 5).rev (0.12f, 0.35f);
    });
    add (CLEAD, "SAXO SINTÉTICO", [] (P& p) {
        p.osc (1, SAXOWT, 0.2f, 0.55f).mono (0.04f, true).f1 (LP24, 6500, 0.1f).amp (0.02f, 0.5f, 0.9f, 0.25f)
         .lfo (1, L_SIN, 5.2f, 0.5f).m (sLfo1, "o1_fine", ct (20)).m (sVel, "o1_pos", 0.6f).rev (0.25f, 0.5f).dly (D_8D, 0.1f, 0.25f);
    });
    add (CPAD, "CORO DE VOCALES", [] (P& p) {
        p.osc (1, VOZAEIOU, 0.0f, 0.4f).uni (1, 8, 0.25f, 1.0f).osc (2, VOZFEM, 0.5f, 0.25f).uni (2, 4, 0.2f).f1 (LP24, 5000, 0.1f)
         .amp (0.6f, 1.0f, 1.0f, 1.8f).lfo (1, L_SMOOTH, 0.12f, 0.0f).m (sLfo1, "o1_pos", 1.0f).m (sLfo1, "o2_pos", -0.6f)
         .rev (0.5f, 0.9f).cho (0.2f);
    });


    // ---- segunda tanda de wavetables de samples ----
    add (CKEY, "PIANO DE COLA MORPH", [] (P& p) {
        p.osc (1, PIANOWT, 0.0f, 0.55f).f1 (LP24, 9000, 0.1f).amp (0.002f, 3.0f, 0.15f, 0.5f).vel (0.85f)
         .env (2, 0.001f, 2.5f, 0.0f, 0.5f).m (sEnv2, "o1_pos", 1.0f).m (sVel, "o1_pos", -0.25f).rev (0.2f, 0.5f);
    });
    add (CKEY, "PIANO SUB DEMBOW", [] (P& p) {
        p.osc (1, PIANOWT, 0.1f, 0.5f).osc (2, BASICO, SIN, 0.35f).tune (2, -12).to (2, DIRECTO).f1 (LP24, 6000, 0.1f)
         .amp (0.002f, 1.2f, 0.0f, 0.3f).env (2, 0.001f, 1.0f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 0.8f).comp (-18, 3, 3).rev (0.15f, 0.4f);
    });
    add (CPLK, "ARPA DE CRISTAL", [] (P& p) {
        p.osc (1, ARPAWT, 0.0f, 0.5f).osc (2, GLASS, 0.6f, 0.2f).tune (2, 12).f1 (LP24, 8000, 0.1f).amp (0.001f, 1.6f, 0.0f, 0.6f)
         .env (2, 0.001f, 1.2f, 0.0f, 0.5f).m (sEnv2, "o1_pos", 0.9f).dly (D_8D, 0.25f, 0.4f).rev (0.35f, 0.7f);
    });
    add (CSTR, "PIZZICATO SINTÉTICO", [] (P& p) {
        p.osc (1, PIZZWT, 0.0f, 0.5f).uni (1, 3, 0.1f, 0.6f).f1 (LP24, 6000, 0.1f).amp (0.001f, 0.6f, 0.0f, 0.2f)
         .env (2, 0.001f, 0.5f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 1.0f).rev (0.25f, 0.55f);
    });
    add (CMAL, "MARIMBA MORPH", [] (P& p) {
        p.osc (1, MARIMBAWT, 0.0f, 0.55f).f1 (LP24, 9000, 0.05f).amp (0.001f, 1.0f, 0.0f, 0.35f)
         .env (2, 0.001f, 0.4f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 1.0f).m (sVel, "o1_pos", -0.4f).dly (D_8D, 0.15f, 0.3f).rev (0.18f, 0.4f);
    });
    add (CFLA, "CAÑA DE LA SIERRA", [] (P& p) {
        p.osc (1, CANAWT, 0.3f, 0.55f).mono (0.05f, true).f1 (LP24, 8000, 0.1f).amp (0.04f, 0.5f, 0.9f, 0.3f)
         .lfo (1, L_SIN, 5.0f, 0.5f).m (sLfo1, "o1_fine", ct (14)).m (sModW, "o1_pos", 0.7f).rev (0.3f, 0.6f).dly (D_8D, 0.15f, 0.3f);
    });
    add (CPAD, "CORO AAH WAVETABLE", [] (P& p) {
        p.osc (1, COROWT, 0.0f, 0.45f).uni (1, 6, 0.2f, 1.0f).f1 (LP24, 6000, 0.1f).amp (0.5f, 1.0f, 1.0f, 1.6f)
         .lfo (1, L_SMOOTH, 0.18f, 0.0f).m (sLfo1, "o1_pos", 1.0f).rev (0.5f, 0.85f).cho (0.2f);
    });
    add (CVOX, "VOZ GRAVE U-O-A", [] (P& p) {
        p.osc (1, VOZGRAVE, 0.0f, 0.55f).uni (1, 2, 0.08f).f1 (LP24, 6000, 0.1f).amp (0.01f, 0.5f, 0.9f, 0.3f)
         .lfoSync (1, L_TRI, S_2, true).m (sLfo1, "o1_pos", 1.0f).dist (SUAVE, 0.25f, 0.4f).rev (0.2f, 0.5f);
    });
    add (CLEAD, "GRITO LEAD", [] (P& p) {
        p.osc (1, GRITOWT, 0.0f, 0.5f).mono (0.04f, true).f1 (LP24, 5500, 0.15f).amp (0.005f, 0.4f, 0.85f, 0.2f)
         .env (2, 0.001f, 0.35f, 0.3f, 0.2f).m (sEnv2, "o1_pos", 0.7f).m (sModW, "o1_pos", 0.5f)
         .dly (D_8D, 0.18f, 0.3f).rev (0.15f, 0.4f);
    });
    add (C808, "808 QUE GRITA", [] (P& p) {
        p.osc (1, SUB808, 0.3f, 0.6f).osc (2, GRITOWT, 0.0f, 0.25f).mono (0.06f).f1 (LP24, 2500, 0.15f)
         .amp (0.001f, 1.5f, 0.6f, 0.3f).env (2, 0.001f, 0.4f, 0.0f, 0.2f).m (sEnv2, "o2_pos", 0.8f).dist (SUAVE, 0.4f, 0.5f).noStd();
    });

    // ---- más icónicos: capas de sample + síntesis ----
    add (CICON, "PIANO MELANCÓLICO 2019", [] (P& p) {
        p.osc (1, PIANOWT, 0.4f, 0.3f).sample (S_PIANO, 0.7f).f1 (LP12, 3500, 0.1f).amp (0.002f, 3.0f, 0.2f, 0.9f)
         .cho (0.15f, 0.2f, 0.3f).rev (0.4f, 0.75f).dly (D_4, 0.12f, 0.3f).eq (0, 1, -3);
    });
    add (CICON, "ARPA ROMÁNTICA 2007", [] (P& p) {
        p.off (1).sample (S_ARPA, 0.85f).f1 (LP24, 8000, 0.05f).amp (0.001f, 3.5f, 0.0f, 0.8f).cho (0.2f).rev (0.35f, 0.7f).dly (D_8D, 0.15f, 0.3f);
    });
    add (CICON, "PIZZ DE SUSPENSO", [] (P& p) {
        p.off (1).sample (S_PIZZ, 0.85f).f1 (LP24, 6000, 0.05f).amp (0.001f, 1.2f, 0.0f, 0.25f).rev (0.3f, 0.6f).dly (D_8, 0.12f, 0.3f);
    });
    add (CICON, "CORO + 808 DE ESTADIO", [] (P& p) {
        p.osc (1, SUB808, 0.2f, 0.5f).tune (1, -12).to (1, DIRECTO).sample (S_CORO_AH, 0.7f, F1, true, true).f1 (LP24, 6000, 0.1f)
         .amp (0.05f, 1.0f, 0.9f, 0.8f).rev (0.45f, 0.85f);
    });
    add (CICON, "STEEL + MARIMBA CARIBE", [] (P& p) {
        p.osc (1, MARIMBAWT, 0.2f, 0.35f).sample (S_STEEL, 0.7f).f1 (LP24, 9000, 0.05f).amp (0.001f, 1.6f, 0.0f, 0.4f)
         .dly (D_8D, 0.18f, 0.3f).rev (0.2f, 0.45f);
    });
    add (CICON, "SAXO DE BACHATA URBANA", [] (P& p) {
        p.osc (1, SAXOWT, 0.3f, 0.3f).sample (S_SAXO, 0.7f).mono (0.04f, true).f1 (LP24, 7000, 0.1f).amp (0.01f, 1.5f, 0.0f, 0.3f)
         .rev (0.35f, 0.65f).dly (D_8D, 0.15f, 0.3f);
    });
    add (CICON, "BOCINA + SIRENA DROP", [] (P& p) {
        p.osc (1, BRASSWT, 0.0f, 0.3f).uni (1, 4, 0.2f).sample (S_BOCINA, 0.75f, F1, true).f1 (LP24, 7000, 0.1f)
         .amp (0.005f, 1.0f, 0.0f, 0.2f).env (2, 0.001f, 0.6f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 1.0f).dly (D_8D, 0.25f, 0.4f).rev (0.2f, 0.5f);
    });
    add (CICON, "FLAUTA SAMPLEADA TRAP", [] (P& p) {
        p.osc (1, CANAWT, 0.4f, 0.3f).sample (S_FLAUTA, 0.65f, F1, true, true).f1 (LP12, 5000, 0.1f).amp (0.03f, 0.5f, 0.9f, 0.4f)
         .dist (CRUSH, 0.15f, 0.25f).rev (0.3f, 0.6f).dly (D_4T, 0.15f, 0.3f);
    });
    add (CICON, "VOCES DEL BARRIO (ARP)", [] (P& p) {
        p.osc (1, VOZGRAVE, 0.0f, 0.5f).f1 (LP24, 7000, 0.1f).amp (0.002f, 0.25f, 0.0f, 0.12f)
         .lfoSync (1, L_UP, S_4, true).m (sLfo1, "o1_pos", 1.0f).arp (A_UPDOWN, R_16, 1, 0.55f, RY_DEMBOW).rev (0.2f, 0.45f);
    });
    add (CICON, "TRES + CONGA TUMBAO (ARP)", [] (P& p) {
        p.osc (1, TRESWT, 0.0f, 0.5f).sample (S_CONGA, 0.4f, DIRECTO, false).f1 (LP24, 8000, 0.1f).amp (0.001f, 0.6f, 0.0f, 0.2f)
         .env (2, 0.001f, 0.5f, 0.0f, 0.2f).m (sEnv2, "o1_pos", 0.8f).arp (A_UP, R_8, 2, 0.6f, RY_TRESILLO).rev (0.15f, 0.4f);
    });
    add (CICON, "RHODES Y VINILO 1999", [] (P& p) {
        p.osc (1, RHODESWT, 0.3f, 0.45f).sample (S_VINILO, 0.35f, DIRECTO, false, true).f1 (LP12, 3200, 0.1f)
         .amp (0.002f, 2.0f, 0.3f, 0.6f).lfo (1, L_SIN, 4.0f, 0.0f, 0.0f, true).m (sLfo1, "o1_pan", 0.3f).cho (0.15f).rev (0.25f, 0.5f);
    });
    add (CICON, "TIMBAL ROLL DE ENTRADA (ARP)", [] (P& p) {
        p.hit (S_TIMBAL, 0.85f, 0.3f).arp (A_UP, R_32, 1, 0.5f).rev (0.15f, 0.4f).noStd();
    });
    add (CTEX, "CUATRO LEJANO", [] (P& p) {
        p.osc (1, CUATROWT, 0.6f, 0.3f).f1 (LP12, 3000, 0.1f)
         .amp (0.002f, 2.0f, 0.3f, 1.2f).rev (0.5f, 0.85f).dly (D_8D, 0.2f, 0.4f);
    });
    add (CTEX, "CORO FANTASMA", [] (P& p) {
        p.osc (1, COROWT, 0.5f, 0.3f).uni (1, 6, 0.3f, 1.0f).f1 (LP24, 3500, 0.15f)
         .amp (1.0f, 1.0f, 1.0f, 2.5f).lfo (1, L_SMOOTH, 0.1f, 0.0f).m (sLfo1, "o1_pos", 0.8f).rev (0.6f, 0.95f);
    });
    add (CTEX, "PIANO NOCTURNO", [] (P& p) {
        p.osc (1, PIANOWT, 0.5f, 0.4f).f1 (LP12, 3000, 0.1f)
         .amp (0.002f, 2.5f, 0.25f, 1.0f).rev (0.4f, 0.75f).dly (D_4, 0.15f, 0.35f);
    });


    // =====================================================================================
    // CORRIDOS Y REGIONAL — el cruce del perreo con lo regional: requinto, docerola, tuba, trompeta,
    // acordeón, güiro de cumbia y el eco sonidero (timbres recreados desde cero)
    // =====================================================================================
    add (CREG, "REQUINTO SIERREÑO PERREO", [] (P& p) {
        p.off (1).sample (S_REQUINTO, 0.85f).f1 (LP24, 11000, 0.05f).amp (0.001f, 2.0f, 0.0f, 0.35f).vel (0.6f)
         .dly (D_8D, 0.12f, 0.25f).rev (0.15f, 0.4f);
    });
    add (CREG, "DOCEROLA TUMBADA", [] (P& p) {
        p.off (1).sample (S_DOCE, 0.85f).f1 (LP24, 10000, 0.05f).amp (0.001f, 3.0f, 0.0f, 0.5f).vel (0.6f)
         .cho (0.2f, 0.25f, 0.35f).rev (0.22f, 0.5f);
    });
    add (CREG, "REQUINTO TUMBADO (ARP)", [] (P& p) {
        p.off (1).sample (S_REQUINTO, 0.85f).f1 (LP24, 10000, 0.05f).amp (0.001f, 0.9f, 0.0f, 0.25f)
         .arp (A_UPDOWN, R_16T, 2, 0.6f).dly (D_8D, 0.12f, 0.25f).rev (0.15f, 0.4f);
    });
    add (CREG, "REQUINTO WAVETABLE PLUCK", [] (P& p) {
        p.osc (1, REQUINTOWT, 0.0f, 0.55f).f1 (LP24, 9000, 0.1f).amp (0.001f, 1.0f, 0.0f, 0.3f)
         .env (2, 0.001f, 0.8f, 0.0f, 0.3f).m (sEnv2, "o1_pos", 1.0f).m (sVel, "o1_pos", -0.3f).dly (D_8D, 0.18f, 0.3f).rev (0.2f, 0.45f);
    });
    add (CREG, "TOLOLOCHE DEMBOW", [] (P& p) {
        p.osc (1, BASICO, SIN, 0.35f).tune (1, -12).to (1, DIRECTO).sample (S_TOLOLOCHE, 0.85f).mono (0.0f)
         .f1 (LP24, 3500, 0.05f).amp (0.001f, 1.0f, 0.0f, 0.2f).comp (-18, 4, 4).noStd();
    });
    add (CREG, "TUBA 808 DE BANDA", [] (P& p) {
        p.osc (1, SUB808, 0.25f, 0.45f).to (1, DIRECTO).sample (S_TUBA, 0.8f).mono (0.05f)
         .f1 (LP24, 3000, 0.1f).amp (0.005f, 0.8f, 0.6f, 0.2f).dist (SUAVE, 0.3f, 0.4f).comp (-18, 4, 4).noStd();
    });
    add (CREG, "TUBA STACCATO", [] (P& p) {
        p.off (1).sample (S_TUBA, 0.9f).f1 (LP24, 4000, 0.05f).amp (0.005f, 0.25f, 0.0f, 0.08f).mono (0.0f).comp (-18, 3, 3).noStd();
    });
    add (CREG, "TUBA WAVETABLE GROWL", [] (P& p) {
        p.osc (1, TUBAWT, 0.0f, 0.55f).osc (2, BASICO, SIN, 0.35f).tune (2, -12).to (2, DIRECTO).mono (0.06f)
         .f1 (LP24, 1800, 0.25f, 0.1f).amp (0.005f, 0.5f, 0.8f, 0.15f).env (2, 0.001f, 0.4f, 0.2f, 0.2f)
         .m (sEnv2, "o1_pos", 0.9f).m (sEnv2, "f1_cut", 0.2f).dist (SUAVE, 0.35f, 0.4f).noStd();
    });
    add (CREG, "TROMPETA MARIACHI LEAD", [] (P& p) {
        p.off (1).sample (S_TROMPETA, 0.85f, F1, true, true).mono (0.03f, true).f1 (LP24, 9000, 0.05f)
         .amp (0.01f, 0.5f, 1.0f, 0.2f).rev (0.25f, 0.55f).dly (D_8D, 0.1f, 0.25f);
    });
    add (CREG, "TROMPETAS EN TERCERAS", [] (P& p) {
        p.osc (1, TROMPETAWT, 0.3f, 0.3f).tune (1, 4).sample (S_TROMPETA, 0.75f, F1, true, true).f1 (LP24, 8000, 0.05f)
         .amp (0.01f, 0.5f, 1.0f, 0.25f).lfo (1, L_SIN, 6.0f, 0.3f).m (sLfo1, "o1_fine", ct (25)).rev (0.25f, 0.55f);
    });
    add (CREG, "CHARCHETA DE BANDA (ARP)", [] (P& p) {
        p.osc (1, TROMPETAWT, 0.2f, 0.45f).uni (1, 3, 0.12f, 0.6f).f1 (LP24, 7000, 0.1f).amp (0.003f, 0.2f, 0.0f, 0.08f)
         .arp (A_ACORDE, R_8, 1, 0.45f, RY_CONTRA).comp (-18, 4, 4).rev (0.12f, 0.35f);
    });
    add (CREG, "ACORDEÓN NORTEÑO", [] (P& p) {
        p.off (1).sample (S_ACORDEON, 0.85f, F1, true, true).f1 (LP24, 7000, 0.05f).amp (0.03f, 0.5f, 1.0f, 0.15f)
         .rev (0.15f, 0.4f);
    });
    add (CREG, "ACORDEÓN PERREO", [] (P& p) {
        p.osc (1, ACORDEON, 0.4f, 0.3f).sample (S_ACORDEON, 0.7f, F1, true, true).f1 (LP24, 6000, 0.1f)
         .amp (0.005f, 0.4f, 0.0f, 0.12f).dist (SUAVE, 0.2f, 0.3f).dly (D_8D, 0.15f, 0.3f).rev (0.15f, 0.4f);
    });
    // cumbia rebajada: el acordeón "lento", más grave y lavado, como cinta a menor velocidad
    add (CREG, "CUMBIA REBAJADA", [] (P& p) {
        p.off (1).sample (S_ACORDEON, 0.85f, F1, true, true, -3.0f).f1 (LP12, 2600, 0.1f).amp (0.08f, 0.5f, 1.0f, 0.6f)
         .cho (0.45f, 0.18f, 0.7f).rev (0.4f, 0.75f).dly (D_4, 0.2f, 0.4f);
    });
    add (CREG, "GÜIRO DE CUMBIA", [] (P& p) { p.hit (S_GUIRO, 0.85f, 0.3f).rev (0.08f, 0.3f).noStd(); });
    add (CREG, "GÜIRO CUMBIA (ARP)", [] (P& p) {
        p.hit (S_GUIRO, 0.8f, 0.2f).arp (A_UP, R_8, 1, 0.5f, RY_RECTO, 0.1f).rev (0.08f, 0.3f).noStd();
    });
    // eco sonidero: lead cuadrado con el delay largo de los bailes
    add (CREG, "LEAD SONIDERO ECO", [] (P& p) {
        p.osc (1, PWM, 0.4f, 0.5f).osc (2, BASICO, SAW, 0.25f).tune (2, 12, 4).mono (0.04f, true).f1 (LP24, 4200, 0.2f)
         .amp (0.003f, 0.3f, 0.85f, 0.2f).lfo (1, L_SIN, 5.5f, 0.4f).m (sLfo1, "o1_fine", ct (15))
         .dly (D_4T, 0.4f, 0.6f).rev (0.3f, 0.6f);
    });
    add (CREG, "SIRENA SONIDERA", [] (P& p) {
        p.off (1).sample (S_SIRENA, 0.8f, F1, true, true).f1 (LP24, 7000, 0.1f).amp (0.01f, 0.5f, 1.0f, 0.4f)
         .dly (D_4T, 0.45f, 0.6f).rev (0.3f, 0.7f).noStd();
    });
    add (CREG, "808 MEXA OSCURO", [] (P& p) {
        p.osc (1, SUB808, 0.45f, 0.6f).mono (0.08f).f1 (LP24, 1400, 0.15f).amp (0.001f, 1.6f, 0.5f, 0.3f)
         .env (2, 0.001f, 0.3f, 0.0f, 0.2f).m (sEnv2, "f1_cut", 0.25f).dist (DURO, 0.35f, 0.45f).noStd();
    });
    add (CREG, "LEAD NEÓN CDMX", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.45f).uni (1, 5, 0.25f, 0.8f).osc (2, GLASS, 0.3f, 0.25f).tune (2, 12).mono (0.05f, true)
         .f1 (LP24, 5200, 0.2f).amp (0.005f, 0.4f, 0.85f, 0.25f).dly (D_8D, 0.22f, 0.35f).rev (0.25f, 0.55f).pha (0.15f, 0.2f, 0.3f);
    });
    add (CREG, "DOCEROLA + PAD NOCTURNO", [] (P& p) {
        p.osc (1, CUERDAS, 0.4f, 0.25f).uni (1, 5, 0.2f, 0.9f).sample (S_DOCE, 0.75f).f1 (LP24, 6500, 0.1f)
         .amp (0.002f, 2.5f, 0.3f, 1.0f).cho (0.2f).rev (0.4f, 0.75f);
    });
    add (CREG, "MARIACHI STAB", [] (P& p) {
        p.osc (1, TROMPETAWT, 0.1f, 0.4f).osc (2, TROMPETAWT, 0.2f, 0.3f).tune (2, 7).sample (S_METALES, 0.5f)
         .f1 (LP24, 9000, 0.05f).amp (0.003f, 0.5f, 0.0f, 0.15f).poly (8).comp (-18, 4, 4).rev (0.18f, 0.45f);
    });


    // =====================================================================================
    // EXPERIMENTALES — sonidos que no existen en otro banco de reggaetón
    // =====================================================================================
    // escaneo aleatorio de wavetables sincronizado al tempo
    {
        struct W { const char* name; int table; int sync; float cut; };
        static const W ws[] = {
            { "VOZ ROBADA S&H",        VOZFEM,   S_16, 5000 }, { "GRITO TARTAMUDO",        GRITOWT,  S_16, 4200 },
            { "CORO DIGITAL ROTO",     COROWT,   S_8,  6000 }, { "METAL QUE HABLA",        FMMET,    S_16, 6500 },
            { "MÁQUINA DE PALABRAS",   VOZAEIOU, S_8T, 5000 }, { "SYNC NERVIOSO",          SYNC,     S_16, 5500 },
            { "PLIEGUE INQUIETO",      FOLD,     S_16T,4800 }, { "BRASS EN CORTOCIRCUITO",  BRASSWT,  S_16, 6000 },
            { "PIANO ESQUIZOFRÉNICO",  PIANOWT,  S_8,  7000 }, { "CHIP AL AZAR",           CHIP,     S_32, 5000 },
        };
        for (auto& w : ws)
            add (CEXP, w.name, [w] (P& p) {
                p.osc (1, w.table, 0.5f, 0.55f).uni (1, 2, 0.1f).f1 (LP24, w.cut, 0.2f).amp (0.002f, 0.4f, 0.8f, 0.2f)
                 .lfoSync (1, L_SH, w.sync, true).m (sLfo1, "o1_pos", 0.9f).m (sLfo1, "f1_cut", 0.12f)
                 .dly (D_8D, 0.2f, 0.4f).rev (0.2f, 0.5f);
            });
    }

    // musicales y frescos: timbres nuevos que encajan directo en una canción
    {
        enum Kind { PLUCK, KEYS, PAD, LEAD, BASS, ARPK, STAB };
        struct F { const char* name; int table; float pos; int kind; int table2; float semi2; };
        static const F fs[] = {
            { "PLUCK CRISTAL DEMBOW",      GLASS,      0.2f, PLUCK, -1, 0 },
            { "PLUCK MARIMBA NEÓN",        MARIMBAWT,  0.1f, PLUCK, GLASS, 12 },
            { "PLUCK STEEL TROPICAL",      STEEL,      0.3f, PLUCK, -1, 0 },
            { "GUITARRA LIMPIA CON ECO",   NYLONWT,    0.2f, PLUCK, -1, 0 },
            { "TRES BRILLANTE",            TRESWT,     0.3f, PLUCK, -1, 0 },
            { "KALIMBA DULCE",             KALIMBA,    0.3f, PLUCK, -1, 0 },
            { "PIZZICATO MODERNO",         PIZZWT,     0.2f, PLUCK, CUERDAS, 12 },
            { "CAMPANA FM SUAVE",          FMMET,      0.15f,PLUCK, -1, 0 },
            { "KEYS NEÓN",                 RHODESWT,   0.3f, KEYS,  PWM, 0 },
            { "PIANO BRILLANTE CHORUS",    PIANOWT,    0.4f, KEYS,  -1, 0 },
            { "RHODES TRÉMOLO",            RHODESWT,   0.5f, KEYS,  -1, 0 },
            { "ÓRGANO GOSPEL PERREO",      ORGANO,     0.5f, KEYS,  -1, 0 },
            { "PAD AURORA",                CUERDAS,    0.4f, PAD,   COROWT, 7 },
            { "PAD CATEDRAL",              CORO,       0.4f, PAD,   ORGANO, 12 },
            { "PAD NOCTURNO SUAVE",        PIANOWT,    0.6f, PAD,   CUATROWT, 12 },
            { "PAD PWM CÁLIDO",            PWM,        0.5f, PAD,   -1, 0 },
            { "CORO ANGELICAL",            COROWT,     0.5f, PAD,   VOZFEM, 12 },
            { "LEAD SUPERSAW ROMÁNTICO",   SIERRA,     0.6f, LEAD,  -1, 0 },
            { "LEAD VOCAL MORPH",          VOZFEM,     0.2f, LEAD,  -1, 0 },
            { "LEAD FLAUTA DE CAÑA",       CANAWT,     0.4f, LEAD,  -1, 0 },
            { "SAXO DIGITAL NOCTURNO",     SAXOWT,     0.4f, LEAD,  -1, 0 },
            { "LEAD CHIP NOSTÁLGICO",      CHIP,       0.4f, LEAD,  -1, 0 },
            { "LEAD SYNC SUAVE",           SYNC,       0.2f, LEAD,  -1, 0 },
            { "BAJO REESE PERREO",         SIERRA,     0.5f, BASS,  -1, 0 },
            { "BAJO SUB REDONDO",          SUB808,     0.1f, BASS,  -1, 0 },
            { "BAJO PLUCK MODERNO",        PWM,        0.3f, BASS,  -1, 0 },
            { "ARP CRISTALINO (ARP)",      GLASS,      0.4f, ARPK,  -1, 0 },
            { "ARPA SOÑADORA (ARP)",       ARPAWT,     0.3f, ARPK,  -1, 0 },
            { "BRASS MODERNO",             BRASSWT,    0.4f, STAB,  -1, 0 },
            { "STAB HOUSE BRILLANTE",      SIERRA,     0.5f, STAB,  PWM, 12 },
        };
        for (auto& f : fs)
            add (CEXP, f.name, [f] (P& p) {
                p.osc (1, f.table, f.pos, 0.5f);
                if (f.table2 >= 0) p.osc (2, f.table2, 0.4f, 0.25f).tune (2, (int) f.semi2);
                switch (f.kind)
                {
                    case PLUCK: p.f1 (LP24, 8000, 0.1f).amp (0.001f, 1.2f, 0.0f, 0.5f).env (2, 0.001f, 0.5f, 0.0f, 0.3f)
                                 .m (sEnv2, "o1_pos", 0.4f).m (sEnv2, "f1_cut", 0.15f).vel (0.6f).dly (D_8D, 0.2f, 0.35f).rev (0.25f, 0.55f); break;
                    case KEYS:  p.f1 (LP12, 6000, 0.1f).amp (0.002f, 2.5f, 0.4f, 0.6f).vel (0.6f).lfo (1, L_SIN, 4.5f, 0.0f, 0.0f, true)
                                 .m (sLfo1, "o1_pan", 0.3f).cho (0.25f).rev (0.25f, 0.55f); break;
                    case PAD:   p.uni (1, 5, 0.22f, 0.9f).f1 (LP24, 3500, 0.15f).amp (0.6f, 1.0f, 1.0f, 1.8f)
                                 .lfo (1, L_SMOOTH, 0.15f, 0.0f, 0.0f, true).m (sLfo1, "o1_pos", 0.3f).m (sLfo1, "f1_cut", 0.08f)
                                 .cho (0.25f).rev (0.45f, 0.8f); break;
                    case LEAD:  p.uni (1, f.table == SIERRA ? 7 : 2, f.table == SIERRA ? 0.3f : 0.08f, 0.8f).mono (0.05f, true)
                                 .f1 (LP24, 6000, 0.15f).amp (0.005f, 0.4f, 0.85f, 0.25f).lfo (1, L_SIN, 5.5f, 0.0f, 0.4f)
                                 .m (sLfo1, "o1_fine", ct (12)).dly (D_8D, 0.2f, 0.35f).rev (0.25f, 0.5f); break;
                    case BASS:  p.osc (2, BASICO, SIN, 0.4f).tune (2, -12).to (2, DIRECTO).mono (0.04f)
                                 .uni (1, f.table == SIERRA ? 3 : 1, 0.15f, 0.3f).f1 (LP24, 1600, 0.2f).amp (0.002f, 0.6f, 0.7f, 0.15f)
                                 .env (2, 0.001f, 0.25f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.25f).comp (-18, 4, 4).noStd(); break;
                    case ARPK:  p.f1 (LP24, 7000, 0.1f).amp (0.001f, 0.4f, 0.0f, 0.3f).arp (A_UPDOWN, R_16, 2, 0.5f)
                                 .dly (D_8D, 0.25f, 0.4f).rev (0.3f, 0.6f); break;
                    default:    p.uni (1, 4, 0.2f, 0.8f).f1 (LP24, 5000, 0.1f).amp (0.003f, 0.35f, 0.0f, 0.15f).poly (8)
                                 .comp (-18, 4, 4).rev (0.2f, 0.45f); break;
                }
            });
    }

    // hechos a mano
    add (CEXP, "ESPEJO INVERTIDO", [] (P& p) {
        p.osc (1, PIANOWT, 0.2f, 0.5f).f1 (LP24, 6000, 0.1f).amp (1.2f, 0.1f, 1.0f, 0.05f).env (2, 1.2f, 0.1f, 1.0f, 0.05f)
         .m (sEnv2, "f1_cut", 0.3f).rev (0.4f, 0.8f);
    });
    add (CEXP, "BAJO QUE HABLA", [] (P& p) {
        p.osc (1, VOZGRAVE, 0.0f, 0.55f).osc (2, BASICO, SIN, 0.4f).tune (2, -12).to (2, DIRECTO).mono (0.06f)
         .f1 (LP24, 2400, 0.3f).amp (0.003f, 0.5f, 0.8f, 0.15f).lfoSync (1, L_TRI, S_8, false)
         .m (sLfo1, "o1_pos", 1.0f).dist (SUAVE, 0.4f, 0.5f).noStd();
    });
    add (CEXP, "CAMPANAS DE OTRO PLANETA", [] (P& p) {
        p.osc (1, FMMET, 0.6f, 0.4f).osc (2, KALIMBA, 0.3f, 0.35f).tune (2, 19).f1 (LP24, 9000, 0.1f)
         .amp (0.001f, 2.5f, 0.0f, 2.0f).lfo (1, L_SH, 6.0f, 0.4f).m (sLfo1, "o2_fine", ct (35))
         .dly (D_8D, 0.3f, 0.55f).rev (0.5f, 0.9f);
    });
    add (CEXP, "ARP EN EL VACÍO (ARP)", [] (P& p) {
        p.osc (1, GLASS, 0.4f, 0.5f).f1 (BP, 1500, 0.5f, 0.0f, 0.6f).amp (0.001f, 0.25f, 0.0f, 0.3f)
         .arp (A_RAND, R_16, 3, 0.35f).lfo (1, L_SMOOTH, 0.2f, 0.0f, 0.0f, true).m (sLfo1, "f1_cut", 0.3f)
         .dly (D_8D, 0.45f, 0.65f).rev (0.55f, 0.9f);
    });
    add (CEXP, "PULSO CARDÍACO", [] (P& p) {
        p.osc (1, SUB808, 0.3f, 0.6f).osc (2, GLASS, 0.5f, 0.2f).tune (2, 24).f1 (LP24, 1200, 0.2f).amp (0.001f, 0.3f, 0.0f, 0.2f)
         .arp (A_UP, R_8, 1, 0.3f, RY_DEMBOW).rev (0.3f, 0.7f).noStd();
    });
    add (CEXP, "RELOJ DERRETIDO (ARP)", [] (P& p) {
        p.osc (1, CAJA, 0.4f, 0.5f).f1 (LP24, 7000, 0.1f).amp (0.001f, 0.6f, 0.0f, 0.5f).arp (A_DOWN, R_8T, 2, 0.5f, RY_RECTO, 0.35f)
         .lfo (1, L_SMOOTH, 0.15f, 0.0f, 0.0f, true).m (sLfo1, "o1_fine", ct (40)).fla (0.3f, 0.08f, 0.6f).rev (0.4f, 0.8f);
    });
    add (CEXP, "ÓRGANO DESAFINADO DE FERIA", [] (P& p) {
        p.osc (1, ORGANO, 0.4f, 0.45f).osc (2, ACORDEON, 0.3f, 0.3f).tune (2, 12, 18).f1 (LP24, 5000, 0.1f)
         .amp (0.01f, 0.5f, 0.9f, 0.3f).lfo (1, L_SMOOTH, 0.7f, 0.0f, 0.0f, true).m (sLfo1, "o1_fine", ct (25))
         .cho (0.4f, 0.6f, 0.6f).dist (CRUSH, 0.2f, 0.25f).rev (0.3f, 0.6f);
    });

    // =====================================================================================
    // GLITCH Y MOVIMIENTO — ritmos dentro del sonido, sincronizados al tempo
    // =====================================================================================
    {
        struct G { const char* name; int table; int sync; int shape; const char* dst; float amt; float cut; };
        static const G gs[] = {
            { "TRANCE GATE DEMBOW",     SIERRA,   S_16,  L_SQR, "o1_lvl", -0.9f, 6000 },
            { "PAD PICADO 1/16",        CUERDAS,  S_16,  L_SQR, "o1_lvl", -0.85f, 5000 },
            { "CORO EN TRESILLOS",      COROWT,   S_8T,  L_SQR, "o1_lvl", -0.9f, 5500 },
            { "FILTRO QUE CAMINA",      SIERRA,   S_8,   L_SH,  "f1_cut", 0.35f, 1500 },
            { "BARRIDO 1/4 BOUNCE",     PWM,      S_4,   L_DOWN,"f1_cut", 0.45f, 800 },
            { "PAN LOCO 1/16",          GLASS,    S_16,  L_SH,  "o1_pan", 0.9f, 7000 },
            { "VOZ EN COMPÁS",          VOZFEM,   S_8,   L_UP,  "o1_pos", 1.0f, 6000 },
            { "MORPH METRALLETA",       FMMET,    S_32,  L_SH,  "o1_pos", 0.8f, 6000 },
            { "WOBBLE MEXA",            TUBAWT,   S_8,   L_SIN, "f1_cut", 0.35f, 700 },
            { "SIDECHAIN FANTASMA",     CUERDAS,  S_4,   L_UP,  "o1_lvl", 0.9f, 5000 },
            { "TARTAMUDEO DE PIANO",    PIANOWT,  S_16T, L_SQR, "o1_lvl", -0.9f, 7000 },
            { "ESCALERA DE OCTAVAS",    SIERRA,   S_16,  L_SH,  "o1_semi", 0.125f, 5000 },
        };
        for (auto& gg : gs)
            add (CGLI, gg.name, [gg] (P& p) {
                p.osc (1, gg.table, 0.4f, 0.5f).uni (1, 3, 0.15f, 0.8f).f1 (LP24, gg.cut, 0.3f).amp (0.005f, 0.5f, 0.9f, 0.3f)
                 .lfoSync (1, gg.shape, gg.sync, false).m (sLfo1, gg.dst, gg.amt).dly (D_8D, 0.15f, 0.3f).rev (0.2f, 0.5f);
            });
    }
    {
        struct A { const char* name; int table; int mode; int rate; int oct; int rhythm; float gate; };
        static const A as[] = {
            { "GLITCH ARP DIGITAL (ARP)",   DIGI,      A_RAND,   R_32,  2, RY_RECTO,   0.3f },
            { "BURBUJAS VOCALES (ARP)",     VOZFEM,    A_RAND,   R_16,  3, RY_RECTO,   0.4f },
            { "CRISTALES DEMBOW (ARP)",     GLASS,     A_UPDOWN, R_16,  3, RY_DEMBOW,  0.35f },
            { "TRESILLO METÁLICO (ARP)",    FMMET,     A_UP,     R_16T, 2, RY_TRESILLO,0.4f },
            { "CASCADA DE CHIPS (ARP)",      CHIP,      A_DOWN,   R_32,  3, RY_RECTO,   0.3f },
            { "ARPA ROTA (ARP)",            ARPAWT,    A_RAND,   R_16,  2, RY_CONTRA,  0.5f },
            { "MARIMBA GLITCH (ARP)",       MARIMBAWT, A_RAND,   R_16T, 2, RY_DEMBOW,  0.45f },
            { "REQUINTO EN ESPIRAL (ARP)",  REQUINTOWT,A_UPDOWN, R_32,  2, RY_RECTO,   0.5f },
        };
        for (auto& a : as)
            add (CGLI, a.name, [a] (P& p) {
                p.osc (1, a.table, 0.3f, 0.5f).f1 (LP24, 6500, 0.2f).amp (0.001f, 0.25f, 0.0f, 0.15f)
                 .arp (a.mode, a.rate, a.oct, a.gate, a.rhythm).lfo (1, L_SH, 7.0f).m (sLfo1, "o1_pos", 0.7f)
                 .dly (D_8D, 0.25f, 0.45f).rev (0.25f, 0.55f);
            });
    }
    add (CGLI, "BITCRUSH RESPIRANDO", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.5f).f1 (LP24, 6000, 0.2f).amp (0.005f, 0.5f, 0.9f, 0.3f).dist (CRUSH, 0.5f, 0.8f)
         .lfo (1, L_SIN, 0.25f, 0.0f, 0.0f, true).m (sLfo1, "dist_drive", 0.4f).m (sLfo1, "f1_cut", 0.15f);
    });
    add (CGLI, "TAPE STOP INVERSO", [] (P& p) {
        p.osc (1, SIERRA, 0.4f, 0.5f).osc (2, BASICO, SQR, 0.3f).tune (2, -12).mono (0.0f).f1 (LP24, 4000, 0.2f)
         .amp (0.005f, 0.5f, 0.9f, 0.4f).env (2, 0.6f, 0.01f, 1.0f, 0.4f).m (sEnv2, "o1_semi", st (12)).m (sEnv2, "o2_semi", st (12))
         .m (sEnv2, "o1_semi", st (-24)).rev (0.2f, 0.5f);
    });
    add (CGLI, "STUTTER DE VOZ HEY", [] (P& p) {
        p.off (1).sample (S_HEY, 0.85f, F1, true, false).f1 (LP24, 12000, 0.05f).amp (0.0005f, 0.01f, 1.0f, 0.2f)
         .lfoSync (1, L_SQR, S_32, false).m (sLfo1, "smp_lvl", -0.9f).dly (D_16, 0.2f, 0.3f).noStd();
    });
    add (CGLI, "PANEO CIRCULAR 8D", [] (P& p) {
        p.osc (1, CORO, 0.3f, 0.45f).uni (1, 4, 0.2f, 0.6f).f1 (LP24, 5000, 0.1f).amp (0.2f, 1.0f, 1.0f, 1.0f)
         .lfo (1, L_SIN, 0.25f, 0.0f, 0.0f, true).m (sLfo1, "o1_pan", 1.0f).rev (0.4f, 0.8f).dly (D_8D, 0.2f, 0.4f);
    });
    add (CGLI, "LFO QUE ACELERA", [] (P& p) {
        p.osc (1, PWM, 0.4f, 0.5f).f1 (LP24, 2500, 0.4f).amp (0.005f, 0.5f, 0.9f, 0.3f).lfo (1, L_SIN, 2.0f)
         .env (2, 3.0f, 1.0f, 1.0f, 0.5f).m (sLfo1, "f1_cut", 0.3f).m (sEnv2, "l1_rate", 0.6f).rev (0.2f, 0.5f);
    });
    add (CGLI, "VINILO ATASCADO", [] (P& p) {
        p.osc (1, PIANO, 0.4f, 0.5f).sample (S_VINILO, 0.4f, DIRECTO, true, true).f1 (LP12, 3000, 0.1f).amp (0.002f, 1.5f, 0.4f, 0.4f)
         .lfoSync (1, L_SQR, S_16, false).m (sLfo1, "o1_lvl", -0.8f).dist (CRUSH, 0.2f, 0.3f);
    });
    add (CGLI, "FILTRO PING-PONG", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.5f).f1 (BP, 900, 0.5f).f2 (BP, 2400, 0.5f).amp (0.005f, 0.5f, 0.9f, 0.3f)
         .lfoSync (1, L_SQR, S_8, false).m (sLfo1, "f1_mix", -0.9f).m (sLfo1, "f2_mix", 0.9f).dly (D_8D, 0.25f, 0.45f);
    });

    // =====================================================================================
    // HÍBRIDOS DE SAMPLES — la biblioteca usada como no se espera
    // =====================================================================================
    {
        struct H { const char* name; int src; float start; float tune; int filt; float cut; float res; bool loop; };
        static const H hs[] = {
            { "CORO CONGELADO",          S_CORO_AH,   0.5f,   0.0f, LP24, 6000, 0.1f, true },
            { "TIMBAL PROFUNDO",         S_TIMBAL,    0.0f, -24.0f, LP24, 3000, 0.2f, false },
            { "CAMPANA EN CÁMARA LENTA", S_CAMPANA,   0.0f, -12.0f, LP24, 8000, 0.1f, false },
            { "BOCINA GIGANTE",          S_BOCINA,    0.0f, -19.0f, LP24, 2500, 0.2f, false },
            { "SAXO SIN ATAQUE",         S_SAXO,      0.25f,  0.0f, LP24, 6000, 0.1f, false },
            { "TROMPETA DESDE EL MEDIO", S_TROMPETA,  0.3f,   0.0f, BP,   1500, 0.3f, true },
            { "PIANO SIN MARTILLO",      S_PIANO,     0.06f,  0.0f, LP12, 6000, 0.1f, false },
            { "CUATRO FANTASMA",         S_CUATRO,    0.04f, 12.0f, HP,   300,  0.2f, false },
            { "HEY GIGANTE",             S_HEY,       0.0f, -12.0f, LP24, 5000, 0.2f, false },
            { "SUSPIRO TONAL",           S_SUSPIRO,   0.0f,  12.0f, LP24, 5000, 0.3f, false },
            { "IMPACTO EN ESCALA",       S_IMPACTO,   0.0f,  12.0f, LP24, 4000, 0.2f, false },
            { "KALIMBA DE ACERO",        S_KALIMBA,   0.0f, -12.0f, PK_DUMMY, 0, 0.0f, false },
            { "SCRATCH MELÓDICO",        S_SCRATCH,   0.0f,   0.0f, LP24, 9000, 0.1f, false },
            { "ACORDEÓN SUBMARINO",      S_ACORDEON,  0.2f, -12.0f, LP24, 900,  0.4f, true },
            { "TUBA ESPACIAL",           S_TUBA,      0.0f,  12.0f, BP,   1200, 0.4f, false },
        };
        for (auto& h : hs)
            add (CHIB, h.name, [h] (P& p) {
                p.off (1).sample (h.src, 0.85f, F1, true, h.loop, h.tune, h.start);
                if (h.filt == PK_DUMMY) p.f1 (LP24, 9000, 0.05f).dist (DURO, 0.3f, 0.4f);
                else p.f1 (h.filt, h.cut, h.res, 0.0f, h.filt == COMB ? 1.0f : 0.0f);
                p.amp (0.01f, 1.0f, h.loop ? 1.0f : 0.0f, 0.8f).dly (D_8D, 0.2f, 0.4f).rev (0.4f, 0.8f);
                if (h.src == S_CUATRO || h.src == S_SUSPIRO) p.comp (-32, 6, 16);   // fuentes suaves: subirlas
            });
    }
    add (CHIB, "REQUINTO + CORO GLITCH", [] (P& p) {
        p.osc (1, COROWT, 0.4f, 0.3f).sample (S_REQUINTO, 0.75f).f1 (LP24, 8000, 0.1f).amp (0.001f, 1.5f, 0.2f, 0.6f)
         .lfoSync (1, L_SH, S_16, true).m (sLfo1, "o1_pos", 0.9f).dly (D_8D, 0.25f, 0.4f).rev (0.3f, 0.6f);
    });
    add (CHIB, "TUBA + VOZ ROBOT", [] (P& p) {
        p.osc (1, VOZGRAVE, 0.3f, 0.4f).sample (S_TUBA, 0.7f).mono (0.05f).f1 (LP24, 3000, 0.25f).amp (0.005f, 0.8f, 0.5f, 0.2f)
         .lfoSync (1, L_TRI, S_8, false).m (sLfo1, "o1_pos", 1.0f).dist (CRUSH, 0.3f, 0.35f).noStd();
    });
    add (CHIB, "MARIMBA + CRISTAL", [] (P& p) {
        p.osc (1, GLASS, 0.4f, 0.25f).tune (1, 12).sample (S_MARIMBA, 0.75f).f1 (LP24, 9000, 0.05f).amp (0.001f, 1.6f, 0.0f, 0.8f)
         .dly (D_8D, 0.3f, 0.5f).rev (0.45f, 0.85f);
    });
    add (CHIB, "KALIMBA + SIRENA DUB", [] (P& p) {
        p.osc (1, KALIMBA, 0.3f, 0.4f).sample (S_SIRENA, 0.25f, F1, true, true).f1 (LP24, 6000, 0.15f).amp (0.001f, 1.2f, 0.2f, 0.8f)
         .dly (D_4T, 0.35f, 0.6f).rev (0.4f, 0.8f);
    });
    add (CHIB, "GÜIRO + ARPA CÓSMICA (ARP)", [] (P& p) {
        p.osc (1, ARPAWT, 0.2f, 0.5f).sample (S_GUIRO, 0.3f, DIRECTO, false).f1 (LP24, 8000, 0.1f).amp (0.001f, 0.5f, 0.0f, 0.4f)
         .arp (A_UPDOWN, R_16, 3, 0.5f, RY_DEMBOW).dly (D_8D, 0.3f, 0.5f).rev (0.4f, 0.8f);
    });
    add (CHIB, "SAXO + VINILO NOIR", [] (P& p) {
        p.osc (1, SAXOWT, 0.4f, 0.3f).sample (S_SAXO, 0.6f).sample (S_SAXO, 0.6f).mono (0.05f, true).f1 (LP12, 3500, 0.15f)
         .amp (0.02f, 1.2f, 0.4f, 0.5f).dist (CRUSH, 0.15f, 0.2f).rev (0.45f, 0.8f);
    });
    add (CHIB, "CONGAS MELÓDICAS EN ECO", [] (P& p) {
        p.off (1).sample (S_CONGA, 0.85f).f1 (LP24, 6000, 0.1f).amp (0.0005f, 0.6f, 0.0f, 0.4f).dly (D_8T, 0.35f, 0.55f).rev (0.3f, 0.6f);
    });
    add (CHIB, "LÁSER EN CASCADA", [] (P& p) {
        p.off (1).sample (S_LASER, 0.8f).f1 (LP24, 9000, 0.05f).amp (0.0005f, 0.4f, 0.0f, 0.3f).arp (A_DOWN, R_16, 2, 0.4f)
         .dly (D_8D, 0.35f, 0.55f).rev (0.3f, 0.6f).noStd();
    });
    add (CHIB, "SILBATO DE PÁJARO", [] (P& p) {
        p.off (1).sample (S_SILBATO, 0.75f, F1, true, false, 12.0f).f1 (LP24, 12000, 0.05f).amp (0.001f, 0.6f, 0.0f, 0.4f)
         .dly (D_8D, 0.25f, 0.4f).rev (0.4f, 0.8f);
    });


    // =====================================================================================
    // REGGAETÓN MEXA — el perreo mexicano de "mix": leads chillones de software, teclado de cumbia
    // turra (con su cruce de turreo/RKT), bajos sucios, orquesta hits, sirenas, láseres y tags pitcheados.
    // Sonido crudo y fiestero, hecho para sonar fuerte en bocina.
    // =====================================================================================
    // leads
    add (CMEXA, "LEAD MIX CHILLÓN", [] (P& p) {
        p.osc (1, SIERRA, 0.7f, 0.5f).uni (1, 7, 0.35f, 0.9f).osc (2, BASICO, SQR, 0.25f).tune (2, 12).mono (0.03f, true)
         .f1 (LP24, 7500, 0.35f).amp (0.002f, 0.3f, 0.9f, 0.15f).lfo (1, L_SIN, 6.5f, 0.0f, 0.25f)
         .m (sLfo1, "o1_fine", ct (20)).m (sLfo1, "o2_fine", ct (20)).dist (DURO, 0.3f, 0.35f).dly (D_8D, 0.18f, 0.3f).rev (0.15f, 0.4f);
    });
    add (CMEXA, "LEAD ALETEO DE MIX", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.55f).uni (1, 3, 0.15f, 0.6f).mono (0.06f, true).f1 (LP24, 3200, 0.55f, 0.15f, 0.5f)
         .amp (0.002f, 0.3f, 0.85f, 0.12f).env (2, 0.001f, 0.18f, 0.2f, 0.1f).m (sEnv2, "f1_cut", 0.35f).m (sEnv2, "o1_semi", st (2))
         .dist (DURO, 0.35f, 0.4f).dly (D_16, 0.12f, 0.25f);
    });
    add (CMEXA, "TECLADO CUMBIA TURRA", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.5f).osc (2, ORGANO, 0.6f, 0.3f).tune (2, 12).mono (0.02f, true).f1 (LP12, 4500, 0.15f)
         .amp (0.003f, 0.4f, 0.85f, 0.15f).lfo (1, L_SIN, 5.8f, 0.0f, 0.3f).m (sLfo1, "o1_fine", ct (30)).m (sLfo1, "o2_fine", ct (30))
         .dist (SUAVE, 0.3f, 0.35f).rev (0.18f, 0.45f);
    });
    add (CMEXA, "TECLADO TURREO OCTAVADO", [] (P& p) {
        p.osc (1, PWM, 0.35f, 0.45f).osc (2, PWM, 0.35f, 0.35f).tune (2, 12, 6).mono (0.0f).f1 (LP24, 5200, 0.2f)
         .amp (0.002f, 0.25f, 0.7f, 0.1f).lfo (1, L_SIN, 6.0f, 0.0f, 0.35f).m (sLfo1, "o1_fine", ct (22)).dist (DURO, 0.25f, 0.3f)
         .dly (D_8, 0.12f, 0.2f);
    });
    add (CMEXA, "TROMPETA SINTÉTICA TURRA", [] (P& p) {
        p.osc (1, BRASSWT, 0.5f, 0.55f).uni (1, 2, 0.08f, 0.4f).mono (0.04f, true).f1 (LP24, 3800, 0.2f)
         .amp (0.01f, 0.3f, 0.9f, 0.12f).env (2, 0.02f, 0.25f, 0.4f, 0.1f).m (sEnv2, "f1_cut", 0.25f)
         .lfo (1, L_SIN, 5.5f, 0.0f, 0.35f).m (sLfo1, "o1_fine", ct (18)).dist (SUAVE, 0.25f, 0.3f).rev (0.15f, 0.4f);
    });
    add (CMEXA, "VOZ CHIPMUNK LEAD", [] (P& p) {
        p.osc (1, VOZFEM, 0.4f, 0.55f).tune (1, 12).mono (0.05f, true).f1 (LP24, 9000, 0.1f).amp (0.005f, 0.3f, 0.9f, 0.15f)
         .lfo (1, L_TRI, 4.0f).m (sLfo1, "o1_pos", 0.3f).lfo (2, L_SIN, 6.0f, 0.0f, 0.3f).m (sLfo2, "o1_fine", ct (25))
         .dly (D_8D, 0.18f, 0.3f).rev (0.15f, 0.4f);
    });
    add (CMEXA, "FLAUTA TRIBAL GUARACHERA", [] (P& p) {
        p.osc (1, CANAWT, 0.5f, 0.55f).noise (0.03f, 1, F1).mono (0.04f, true).f1 (LP12, 5000, 0.15f)
         .amp (0.01f, 0.3f, 0.9f, 0.15f).lfo (1, L_SIN, 5.5f, 0.0f, 0.3f).m (sLfo1, "o1_fine", ct (20))
         .dly (D_8D, 0.2f, 0.35f).rev (0.2f, 0.45f);
    });
    add (CMEXA, "CHIP PERREO", [] (P& p) {
        p.osc (1, CHIP, 0.5f, 0.5f).mono (0.0f).f1 (LP24, 9000, 0.05f).amp (0.001f, 0.2f, 0.8f, 0.08f)
         .lfo (1, L_SIN, 7.0f, 0.0f, 0.25f).m (sLfo1, "o1_fine", ct (25)).dly (D_16, 0.15f, 0.3f);
    });
    // supersaws de antro
    add (CMEXA, "SUPERSAW DE ANTRO", [] (P& p) {
        p.osc (1, SIERRA, 0.65f, 0.45f).uni (1, 8, 0.4f, 1.0f).osc (2, SIERRA, 0.65f, 0.3f).tune (2, 12).uni (2, 5, 0.3f, 1.0f)
         .f1 (LP24, 8000, 0.15f).amp (0.005f, 0.5f, 0.9f, 0.3f).dist (SUAVE, 0.2f, 0.3f).rev (0.25f, 0.55f).dly (D_8D, 0.15f, 0.3f);
    });
    add (CMEXA, "SUPERSAW BOMBEANDO", [] (P& p) {
        p.osc (1, SIERRA, 0.65f, 0.5f).uni (1, 8, 0.4f, 1.0f).f1 (LP24, 7000, 0.15f).amp (0.005f, 0.5f, 0.9f, 0.3f)
         .lfoSync (1, L_UP, S_4, false).m (sLfo1, "o1_lvl", 0.9f).rev (0.25f, 0.55f);
    });
    add (CMEXA, "ARP SUPERSAW DE MIX (ARP)", [] (P& p) {
        p.osc (1, SIERRA, 0.6f, 0.5f).uni (1, 6, 0.3f, 0.9f).f1 (LP24, 6500, 0.25f).amp (0.001f, 0.18f, 0.0f, 0.1f)
         .arp (A_UPDOWN, R_16, 2, 0.5f, RY_DEMBOW).dly (D_8D, 0.2f, 0.35f).rev (0.2f, 0.45f);
    });
    // plucks, keys y stabs
    add (CMEXA, "PLUCK CUADRADO DE MIX", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.5f).osc (2, BASICO, SAW, 0.3f).tune (2, 12, 8).f1 (LP24, 2500, 0.35f)
         .amp (0.001f, 0.28f, 0.0f, 0.12f).env (2, 0.001f, 0.2f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.35f).dly (D_8D, 0.2f, 0.35f);
    });
    add (CMEXA, "PIANO BRILLANTE DE MIX", [] (P& p) {
        p.osc (1, PIANOWT, 0.7f, 0.5f).sample (S_PIANO, 0.5f).f1 (LP24, 11000, 0.05f).amp (0.001f, 1.8f, 0.2f, 0.4f)
         .vel (0.5f).cho (0.25f).eq (0, 0, 4).rev (0.2f, 0.45f);
    });
    add (CMEXA, "CAMPANITA FM DE MIX", [] (P& p) {
        p.osc (1, FMMET, 0.25f, 0.5f).osc (2, GLASS, 0.5f, 0.25f).tune (2, 12).f1 (LP24, 10000, 0.05f)
         .amp (0.001f, 0.9f, 0.0f, 0.4f).dly (D_8D, 0.25f, 0.4f).rev (0.2f, 0.5f);
    });
    add (CMEXA, "BRASS BARATO DE MIX", [] (P& p) {
        p.osc (1, SIERRA, 0.4f, 0.45f).uni (1, 3, 0.12f, 0.6f).osc (2, BRASSWT, 0.4f, 0.35f).f1 (LP24, 2200, 0.2f)
         .amp (0.005f, 0.3f, 0.0f, 0.12f).env (2, 0.01f, 0.2f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.3f).poly (8).comp (-18, 4, 4)
         .rev (0.15f, 0.35f);
    });
    add (CMEXA, "ORQUESTA HIT DE MIX", [] (P& p) {
        p.off (1).sample (S_ORQUESTA, 0.9f).f1 (LP24, 12000, 0.05f).amp (0.0005f, 0.6f, 0.0f, 0.3f)
         .dist (SUAVE, 0.2f, 0.25f).dly (D_8D, 0.15f, 0.25f).rev (0.15f, 0.4f).noStd();
    });
    add (CMEXA, "CORO AAH DE MIX", [] (P& p) {
        p.off (1).sample (S_CORO_AH, 1.0f).f1 (LP24, 9000, 0.05f).amp (0.002f, 0.6f, 1.0f, 0.2f).poly (8).comp (-24, 4, 8)
         .rev (0.2f, 0.5f).noStd();
    });
    add (CMEXA, "TAG DE VOZ PITCHEADA", [] (P& p) {
        p.off (1).sample (S_HOOK, 0.85f, F1, true, false, 7.0f).f1 (LP24, 12000, 0.05f).amp (0.001f, 0.6f, 0.0f, 0.3f)
         .dly (D_8D, 0.3f, 0.45f).rev (0.2f, 0.45f).noStd();
    });
    // bajos
    add (CMEXA, "BAJO PERREO MEXA SUCIO", [] (P& p) {
        p.osc (1, SUB808, 0.5f, 0.6f).osc (2, SIERRA, 0.4f, 0.2f).uni (2, 3, 0.2f, 0.3f).mono (0.05f).f1 (LP24, 1400, 0.25f)
         .amp (0.001f, 0.9f, 0.6f, 0.2f).env (2, 0.001f, 0.12f, 0.0f, 0.1f).m (sEnv2, "o1_semi", st (12))
         .dist (DURO, 0.55f, 0.55f).comp (-18, 4, 5).noStd();
    });
    add (CMEXA, "808 TURREO", [] (P& p) {
        p.osc (1, SUB808, 0.2f, 0.75f).mono (0.08f).f1 (LP24, 2200, 0.1f).amp (0.001f, 1.2f, 0.5f, 0.25f)
         .env (2, 0.001f, 0.06f, 0.0f, 0.05f).m (sEnv2, "o1_semi", st (14)).dist (SUAVE, 0.35f, 0.4f).noStd();
    });
    add (CMEXA, "BAJO CUADRADO FIESTERO", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.5f).osc (2, BASICO, SIN, 0.45f).tune (2, -12).to (2, DIRECTO).mono (0.03f)
         .f1 (LP24, 1100, 0.3f).amp (0.001f, 0.4f, 0.6f, 0.1f).env (2, 0.001f, 0.15f, 0.0f, 0.1f).m (sEnv2, "f1_cut", 0.3f)
         .comp (-18, 4, 4).noStd();
    });
    add (CMEXA, "REESE MEXA", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.5f).uni (1, 4, 0.3f, 0.5f).osc (2, BASICO, SIN, 0.4f).tune (2, -12).to (2, DIRECTO).mono (0.05f)
         .f1 (LP24, 900, 0.3f).amp (0.003f, 0.6f, 0.8f, 0.15f).lfo (1, L_SIN, 0.3f, 0.0f, 0.0f, true).m (sLfo1, "f1_cut", 0.12f)
         .dist (DURO, 0.4f, 0.45f).noStd();
    });
    // efectos de DJ de mix
    add (CMEXA, "SIRENA FIESTERA", [] (P& p) {
        p.osc (1, BASICO, SQR, 0.45f).mono (0.0f).f1 (LP24, 5000, 0.1f).amp (0.01f, 0.5f, 1.0f, 0.3f)
         .lfo (1, L_TRI, 1.6f, 0.0f, 0.0f, true).m (sLfo1, "o1_semi", st (7)).dist (SUAVE, 0.3f, 0.3f).dly (D_4T, 0.25f, 0.45f).noStd();
    });
    add (CMEXA, "LÁSER WIU WIU", [] (P& p) {
        p.osc (1, SIERRA, 0.5f, 0.5f).mono (0.0f).f1 (LP24, 8000, 0.2f).amp (0.001f, 0.3f, 0.0f, 0.15f)
         .env (2, 0.001f, 0.25f, 0.0f, 0.15f).m (sEnv2, "o1_semi", st (24)).dly (D_8D, 0.3f, 0.45f).noStd();
    });
    add (CMEXA, "BOCINA DE SONIDO", [] (P& p) {
        p.off (1).sample (S_BOCINA, 0.85f).f1 (LP24, 12000, 0.05f).amp (0.001f, 0.6f, 0.0f, 0.4f)
         .dly (D_8D, 0.3f, 0.5f).rev (0.2f, 0.5f).noStd();
    });
    add (CMEXA, "SILBATO DE PERREO MEXA", [] (P& p) {
        p.off (1).sample (S_SILBATO, 0.8f, F1, true, false, 5.0f).f1 (LP24, 12000, 0.05f).amp (0.001f, 0.5f, 0.0f, 0.3f)
         .dly (D_8D, 0.25f, 0.4f).noStd();
    });
    add (CMEXA, "TIMBAL ROLL DE MIX (ARP)", [] (P& p) {
        p.hit (S_TIMBAL_ALTO, 0.85f, 0.25f).arp (A_DOWN, R_16T, 1, 0.5f).rev (0.15f, 0.35f).noStd();
    });
    add (CMEXA, "SUBIDA DE MIX", [] (P& p) {
        p.osc (1, SIERRA, 0.6f, 0.45f).uni (1, 6, 0.35f, 1.0f).mono (0.0f).f1 (HP, 200, 0.3f).amp (0.05f, 0.5f, 1.0f, 0.4f)
         .env (2, 4.0f, 0.1f, 1.0f, 0.3f).m (sEnv2, "o1_semi", st (12)).m (sEnv2, "f1_cut", 0.4f).rev (0.3f, 0.6f).noStd();
    });

    return v;
}
} // namespace

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> list = []
    {
        std::vector<FactoryPreset> l = {

        { "INIT", "INIT", [] (PresetBuilder& b) { b.set ("o1_pos", 0.667f); } },

        { "PLUCKS", "PLUCK BELLAKEO", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 3); b.set ("o1_pos", 0.35f); b.set ("o1_lvl", 0.7f);
            b.set ("o2_on", 1); b.set ("o2_wt", 2); b.set ("o2_pos", 0.3f); b.set ("o2_lvl", 0.35f); b.set ("o2_uni", 3); b.set ("o2_det", 0.2f);
            b.set ("o3_on", 1); b.set ("o3_wt", 4); b.set ("o3_pos", 0.4f); b.set ("o3_lvl", 0.4f); b.set ("o3_dest", 1);
            b.set ("f1_type", 0); b.set ("f1_cut", 600); b.set ("f1_res", 0.25f);
            b.set ("f2_on", 1); b.set ("f2_type", 5); b.set ("f2_cut", 2500); b.set ("f2_res", 0.3f);
            b.set ("e1_a", 0.001f); b.set ("e1_d", 0.45f); b.set ("e1_s", 0.0f); b.set ("e1_r", 0.3f);
            b.set ("e2_a", 0.001f); b.set ("e2_d", 0.25f); b.set ("e2_s", 0.0f); b.set ("e2_r", 0.2f);
            b.set ("l1_rate", 0.3f);
            b.mod (sEnv2, "f1_cut", 0.45f); b.mod (sEnv2, "f2_cut", 0.3f); b.mod (sEnv2, "o1_pos", 0.3f);
            b.mod (sLfo1, "o2_pos", 0.25f); b.mod (sMacro1, "f1_cut", 0.4f);
            b.set ("dly_on", 1); b.set ("dly_mix", 0.25f); b.set ("dly_time", 2); b.set ("dly_fb", 0.35f);
            b.set ("rev_mix", 0.2f);
        } },

        { "808 Y BAJOS", "808 REGGAELUX", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 5); b.set ("o1_pos", 0.35f);
            b.set ("e3_a", 0.001f); b.set ("e3_d", 0.07f); b.set ("e3_s", 0.0f); b.set ("e3_r", 0.07f);
            b.mod (sEnv3, "o1_semi", 0.1f); b.mod (sMacro1, "dist_drive", 0.5f);
            b.set ("voices", 1); b.set ("glide", 0.12f);
            b.set ("f1_type", 0); b.set ("f1_cut", 2500); b.set ("f1_res", 0.05f);
            b.set ("e1_a", 0.001f); b.set ("e1_d", 0.9f); b.set ("e1_s", 0.7f); b.set ("e1_r", 0.35f);
            b.set ("dist_on", 1); b.set ("dist_drive", 0.3f); b.set ("rev_on", 0);
        } },

        { "808 Y BAJOS", "REESE MALIANTEO", [] (PresetBuilder& b)
        {
            b.set ("o1_pos", 0.667f); b.set ("o1_uni", 4); b.set ("o1_det", 0.35f); b.set ("o1_spr", 0.8f);
            b.set ("o2_on", 1); b.set ("o2_pos", 0.0f); b.set ("o2_semi", -12); b.set ("o2_lvl", 0.6f); b.set ("o2_dest", 3);
            b.set ("f1_type", 0); b.set ("f1_cut", 700); b.set ("f1_res", 0.35f);
            b.set ("l1_rate", 0.3f); b.mod (sLfo1, "f1_cut", 0.1f); b.mod (sMacro1, "o1_det", 0.4f);
            b.set ("voices", 1); b.set ("glide", 0.2f);
            b.set ("cho_on", 1); b.set ("cho_mix", 0.25f); b.set ("dist_on", 1); b.set ("dist_drive", 0.25f); b.set ("rev_on", 0);
            b.set ("e1_a", 0.004f); b.set ("e1_d", 0.4f); b.set ("e1_s", 0.85f); b.set ("e1_r", 0.18f);
        } },

        { "LEADS", "LEAD SANDUNGUEO", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 1); b.set ("o1_pos", 0.3f); b.set ("o1_uni", 2); b.set ("o1_det", 0.15f);
            b.set ("l1_rate", 0.4f); b.mod (sLfo1, "o1_pos", 0.2f);
            b.set ("l2_rate", 5.5f); b.set ("l2_delay", 0.35f); b.mod (sLfo2, "o1_fine", 0.03f);
            b.mod (sModW, "o1_fine", 0.06f);
            b.set ("voices", 1); b.set ("glide", 0.18f);
            b.set ("f1_type", 1); b.set ("f1_cut", 3500); b.set ("f1_res", 0.2f);
            b.set ("cho_on", 1); b.set ("cho_mix", 0.2f); b.set ("dly_on", 1); b.set ("dly_mix", 0.22f); b.set ("rev_mix", 0.18f);
            b.set ("e1_a", 0.005f); b.set ("e1_d", 0.3f); b.set ("e1_s", 0.8f); b.set ("e1_r", 0.15f);
        } },

        { "CAMPANAS Y MALLETS", "BELL SAFAERA", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 3); b.set ("o1_pos", 0.1f);
            b.set ("e2_a", 0.001f); b.set ("e2_d", 0.8f); b.set ("e2_s", 0.0f);
            b.mod (sEnv2, "o1_pos", 0.6f); b.mod (sVel, "o1_pos", 0.2f);
            b.set ("e1_a", 0.001f); b.set ("e1_d", 1.4f); b.set ("e1_s", 0.0f); b.set ("e1_r", 1.1f);
            b.set ("f1_type", 2); b.set ("f1_cut", 9000);
            b.set ("rev_mix", 0.35f); b.set ("rev_size", 0.7f); b.set ("dly_on", 1); b.set ("dly_mix", 0.2f);
        } },

        { "PADS Y ATMÓSFERAS", "PAD MADRUGADA", [] (PresetBuilder& b)
        {
            b.set ("o1_pos", 0.667f); b.set ("o1_uni", 7); b.set ("o1_det", 0.3f); b.set ("o1_spr", 1.0f);
            b.set ("o2_on", 1); b.set ("o2_wt", 2); b.set ("o2_pos", 0.2f); b.set ("o2_lvl", 0.4f); b.set ("o2_uni", 3);
            b.set ("l1_shape", 1); b.set ("l1_rate", 0.1f); b.mod (sLfo1, "o2_pos", 0.5f);
            b.set ("e1_a", 0.6f); b.set ("e1_d", 1.0f); b.set ("e1_s", 0.8f); b.set ("e1_r", 1.5f);
            b.set ("f1_type", 0); b.set ("f1_cut", 1800); b.set ("f1_res", 0.15f); b.mod (sMacro1, "f1_cut", 0.35f);
            b.set ("cho_on", 1); b.set ("cho_mix", 0.4f); b.set ("rev_mix", 0.45f); b.set ("rev_size", 0.85f);
            b.set ("dem_on", 1); b.set ("dem_amt", 0.6f);
        } },

        { "VOCES Y COROS", "VOCAL PERREO", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 2); b.set ("o1_pos", 0.0f); b.set ("o1_uni", 2); b.set ("o1_det", 0.1f);
            b.set ("l1_shape", 1); b.set ("l1_sync", 5); b.set ("l1_mode", 1); b.mod (sLfo1, "o1_pos", 0.9f);
            b.set ("f1_type", 3); b.set ("f1_cut", 5000);
            b.set ("e1_a", 0.005f); b.set ("e1_d", 0.3f); b.set ("e1_s", 0.9f); b.set ("e1_r", 0.2f);
            b.set ("voices", 1); b.set ("glide", 0.1f);
            b.set ("dly_on", 1); b.set ("dly_mix", 0.2f); b.set ("rev_mix", 0.2f);
        } },

        { "808 Y BAJOS", "WOBBLE DEMBOW", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 7); b.set ("o1_pos", 0.5f);
            b.set ("o2_on", 1); b.set ("o2_semi", -12); b.set ("o2_dest", 3); b.set ("o2_lvl", 0.5f);
            b.set ("l1_sync", 6); b.set ("l1_mode", 1); b.mod (sLfo1, "f1_cut", 0.35f); b.mod (sLfo1, "o1_pos", 0.2f);
            b.set ("f1_type", 0); b.set ("f1_cut", 600); b.set ("f1_res", 0.45f);
            b.set ("dist_on", 1); b.set ("dist_drive", 0.4f); b.set ("dist_type", 2); b.set ("dist_mix", 0.6f);
            b.set ("voices", 1); b.set ("rev_on", 0); b.set ("dem_on", 1); b.set ("dem_amt", 0.5f);
        } },

        { "PLUCKS", "FLANGER CALLEJERO", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 8); b.set ("o1_pos", 0.3f); b.mod (sEnv2, "o1_pos", 0.5f);
            b.set ("f1_type", 0); b.set ("f1_cut", 1200); b.set ("f1_res", 0.3f);
            b.set ("fla_on", 1); b.set ("fla_mix", 0.55f); b.set ("fla_rate", 0.35f); b.mod (sMacro1, "fla_mix", 0.4f);
            b.set ("dly_on", 1); b.set ("dly_mix", 0.2f); b.set ("dly_time", 1);
            b.set ("e1_a", 0.001f); b.set ("e1_d", 0.35f); b.set ("e1_s", 0.25f); b.set ("e1_r", 0.25f);
        } },

        { "FLAUTAS Y VIENTOS", "FLAUTA ROMÁNTICA", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 11); b.set ("o1_pos", 0.3f);
            b.set ("l1_rate", 5.0f); b.set ("l1_delay", 0.5f); b.mod (sLfo1, "o1_fine", 0.025f);
            b.set ("smp_on", 1); b.set ("smp_type", 1); b.set ("smp_lvl", 0.08f);
            b.set ("e1_a", 0.06f); b.set ("e1_d", 0.3f); b.set ("e1_s", 0.8f); b.set ("e1_r", 0.4f);
            b.set ("voices", 4); b.set ("rev_mix", 0.3f); b.set ("dly_on", 1); b.set ("dly_mix", 0.15f);
        } },

        { "LEADS", "EXPANDER SECO", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 10); b.set ("o1_pos", 0.4f); b.set ("o1_uni", 2);
            b.set ("f1_type", 1); b.set ("f1_cut", 2200); b.set ("f1_res", 0.3f); b.mod (sEnv2, "f1_cut", 0.3f);
            b.set ("exp_on", 1); b.set ("exp_thr", -22.0f); b.set ("exp_ratio", 4.0f);
            b.set ("dist_on", 1); b.set ("dist_drive", 0.25f); b.set ("dist_type", 1); b.set ("comp_on", 1);
        } },

        { "ARPS Y SECUENCIAS", "ARP PLASTICO", [] (PresetBuilder& b)
        {
            b.set ("o1_wt", 6); b.set ("o1_pos", 0.5f); b.mod (sEnv2, "o1_pos", 0.4f);
            b.set ("e1_d", 0.2f); b.set ("e1_s", 0.0f); b.set ("e1_r", 0.15f);
            b.set ("f1_cut", 4000);
            b.set ("dly_on", 1); b.set ("dly_time", 3); b.set ("dly_mix", 0.3f); b.set ("dly_fb", 0.5f);
            b.set ("pha_on", 1); b.set ("pha_mix", 0.4f);
            b.set ("arp_on", 1); b.set ("arp_mode", 2); b.set ("arp_rate", 3); b.set ("arp_oct", 2); b.set ("arp_gate", 0.5f);
        } },

        { "808 Y BAJOS", "PASADO DE LANZA", [] (PresetBuilder& b)
        {
            b.set ("o1_pos", 0.667f); b.set ("o1_uni", 6); b.set ("o1_det", 0.4f); b.set ("o1_spr", 0.9f);
            b.set ("o2_on", 1); b.set ("o2_pos", 0.0f); b.set ("o2_semi", -12); b.set ("o2_dest", 3); b.set ("o2_lvl", 0.55f);
            b.set ("f1_type", 0); b.set ("f1_cut", 500); b.set ("f1_res", 0.45f);
            b.set ("dist_on", 1); b.set ("dist_type", 2); b.set ("dist_drive", 0.1f); b.set ("dist_mix", 0.8f);
            b.set ("cho_on", 1); b.set ("cho_mix", 0.0f); b.set ("dem_on", 1); b.set ("dem_amt", 0.0f); b.set ("rev_mix", 0.1f);
            b.mod (sMacro1, "dist_drive", 0.6f); b.mod (sMacro1, "f1_cut", 0.3f); b.mod (sMacro1, "rev_mix", 0.35f);
            b.mod (sMacro1, "cho_mix", 0.4f); b.mod (sMacro1, "dem_amt", 0.5f); b.mod (sMacro1, "o1_det", 0.3f);
            b.set ("macro1", 0.75f);
            b.set ("voices", 1); b.set ("glide", 0.25f);
        } }
        };
        auto bank = buildBank();
        l.insert (l.end(), bank.begin(), bank.end());
        // los presets se agrupan por categoría (orden estable dentro de cada una)
        juce::StringArray cats { "INIT" };
        for (auto* c : { CICON, CMEXA, C808, CPLK, CMAL, CLEAD, CFLA, CBRS, CSTR, CKEY, CGTR, CPAD, CVOX, CCHOP, CINST, CREG, CARP, CFX, CPERC, CLAT, CTEX, CEXP, CGLI, CHIB })
            cats.add (U (c));
        for (auto& p : l) cats.addIfNotAlreadyThere (U (p.category));
        std::stable_sort (l.begin(), l.end(), [cats] (const FactoryPreset& a, const FactoryPreset& b)
        {
            return cats.indexOf (U (a.category)) < cats.indexOf (U (b.category));
        });
        return l;
    }();
    return list;
}

juce::StringArray factoryCategories()
{
    juce::StringArray c;
    for (auto& p : factoryPresets()) c.addIfNotAlreadyThere (U (p.category));
    return c;
}
} // namespace rx
