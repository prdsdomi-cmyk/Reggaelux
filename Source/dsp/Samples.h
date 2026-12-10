#pragma once
// Biblioteca de samples de fábrica de Reggaelux.
// Todo se sintetiza aquí (modelos modales, Karplus-Strong, voz por formantes, aditiva, ruido filtrado):
// no hay grabaciones de terceros, así que el contenido es 100 % propio y se puede vender sin licencias.
#include "Synth.h"
#include <thread>
#include <cstring>

namespace rx
{
namespace smp
{
constexpr double SR = 48000.0;
constexpr double twoPi = juce::MathConstants<double>::twoPi;
using Vec = std::vector<float>;

inline int ns (double sec) { return juce::jmax (1, (int) (sec * SR)); }
inline double midiHz (double m) { return 440.0 * std::exp2 ((m - 69.0) / 12.0); }

//==============================================================================
struct BQ
{
    enum Type { LP, HP, BP, PK };
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    BQ() = default;
    BQ (Type t, double f, double q, double db = 0.0) { set (t, f, q, db); }
    void set (Type t, double f, double q, double db = 0.0)
    {
        f = juce::jlimit (10.0, SR * 0.49, f);
        const double w = twoPi * f / SR, c = std::cos (w), al = std::sin (w) / (2.0 * juce::jmax (0.05, q));
        double a0 = 1.0 + al;
        switch (t)
        {
            case LP: b0 = (1 - c) * 0.5; b1 = 1 - c; b2 = b0; a1 = -2 * c; a2 = 1 - al; break;
            case HP: b0 = (1 + c) * 0.5; b1 = -(1 + c); b2 = b0; a1 = -2 * c; a2 = 1 - al; break;
            case BP: b0 = al; b1 = 0; b2 = -al; a1 = -2 * c; a2 = 1 - al; break;
            case PK:
            {
                const double A = std::pow (10.0, db / 40.0);
                b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A;
                break;
            }
        }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }
    float operator() (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
};

inline void filt (Vec& v, BQ f) { for (auto& x : v) x = f (x); }
inline Vec noise (int n, juce::Random& r) { Vec v ((size_t) n); for (auto& x : v) x = r.nextFloat() * 2.0f - 1.0f; return v; }

inline void addInto (Vec& dst, const Vec& src, float g = 1.0f, int offset = 0)
{
    if (dst.size() < src.size() + (size_t) offset) dst.resize (src.size() + (size_t) offset, 0.0f);
    for (size_t i = 0; i < src.size(); ++i) dst[i + (size_t) offset] += src[i] * g;
}

inline void normalize (Vec& v, float peak = 0.85f)
{
    float m = 1.0e-6f;
    for (auto x : v) m = juce::jmax (m, std::abs (x));
    for (auto& x : v) x *= peak / m;
}

inline void dcBlock (Vec& v) { float x1 = 0, y1 = 0; for (auto& x : v) { const float y = x - x1 + 0.995f * y1; x1 = x; y1 = y; x = y; } }

inline void fadeOut (Vec& v, double sec)
{
    const int f = juce::jmin ((int) v.size(), ns (sec));
    for (int i = 0; i < f; ++i) v[v.size() - 1 - (size_t) i] *= (float) i / (float) f;
}

inline void fadeIn (Vec& v, double sec)
{
    const int f = juce::jmin ((int) v.size(), ns (sec));
    for (int i = 0; i < f; ++i) v[(size_t) i] *= (float) i / (float) f;
}

inline void softClip (Vec& v, float drive) { for (auto& x : v) x = std::tanh (x * drive); }

// Seno amortiguado (modo): f Hz, amplitud, tiempo a -60 dB.
inline void mode (Vec& v, double f, double amp, double t60, int offset = 0, double phase = 0.0)
{
    if (f <= 0.0 || f >= SR * 0.45 || amp == 0.0) return;
    const double r = std::pow (0.001, 1.0 / (t60 * SR));
    const std::complex<double> rot = std::polar (r, twoPi * f / SR);
    std::complex<double> z = std::polar (amp, phase);
    for (size_t i = (size_t) offset; i < v.size(); ++i)
    {
        v[i] += (float) z.imag();
        z *= rot;
        if (std::norm (z) < 1.0e-12) break;
    }
}

// Ráfaga de ruido con decaimiento exponencial, filtrada.
inline Vec burst (double dur, double t60, BQ f, juce::Random& r)
{
    Vec v = noise (ns (dur), r);
    const double k = std::pow (0.001, 1.0 / (t60 * SR));
    double g = 1.0;
    for (auto& x : v) { x = f (x) * (float) g; g *= k; }
    return v;
}

// Karplus-Strong: cuerda pulsada.
inline Vec pluck (double f, double dur, float bright, float pick, double t60, juce::Random& r, float excAmp = 1.0f)
{
    const int N = ns (dur);
    Vec out ((size_t) N, 0.0f);
    const double L = SR / f;
    const float s = 0.5f - 0.45f * bright;   // mezcla del filtro de pérdidas
    const double g = std::pow (0.001, 1.0 / (f * t60));
    const int M = (int) std::ceil (L) + 8;
    Vec buf ((size_t) M, 0.0f);
    // excitación: ruido suavizado según brillo, con peine de posición de púa
    const int el = (int) L;
    Vec exc ((size_t) el);
    float lp = 0.0f;
    const float a = 0.15f + 0.8f * bright;
    for (auto& x : exc) { lp += a * ((r.nextFloat() * 2.0f - 1.0f) - lp); x = lp; }
    const int pd = juce::jmax (1, (int) (pick * (float) el));
    for (int i = el - 1; i >= pd; --i) exc[(size_t) i] -= exc[(size_t) (i - pd)];
    int w = 0;
    float prev = 0.0f;
    for (int n = 0; n < N; ++n)
    {
        double rp = (double) w - (L - (double) s);
        while (rp < 0.0) rp += M;
        const int i0 = (int) rp % M;
        const float fr = (float) (rp - std::floor (rp));
        const float d = buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) ((i0 + 1) % M)] * fr;
        const float y = (float) g * ((1.0f - s) * d + s * prev);
        prev = d;
        const float x = n < el ? exc[(size_t) n] * excAmp : 0.0f;
        buf[(size_t) w] = y + x;
        out[(size_t) n] = y + x;
        w = (w + 1) % M;
    }
    dcBlock (out);
    return out;
}

//==============================================================================
// Voz por formantes
struct Formants { double f[5], bw[5], db[5]; };

inline Formants vowel (char v, int kind)   // kind: 0 tenor, 1 alto, 2 soprano
{
    static const Formants tenor[5] = {
        { { 650, 1080, 2650, 2900, 3250 }, { 80, 90, 120, 130, 140 }, { 0, -6, -7, -8, -22 } },    // a
        { { 400, 1700, 2600, 3200, 3580 }, { 70, 80, 100, 120, 120 }, { 0, -14, -12, -14, -20 } }, // e
        { { 290, 1870, 2800, 3250, 3540 }, { 40, 90, 100, 120, 120 }, { 0, -15, -18, -20, -30 } }, // i
        { { 400, 800, 2600, 2800, 3000 },  { 40, 80, 100, 120, 120 }, { 0, -10, -12, -12, -26 } }, // o
        { { 350, 600, 2700, 2900, 3300 },  { 40, 60, 100, 120, 120 }, { 0, -20, -17, -14, -26 } } };// u
    static const Formants alto[5] = {
        { { 800, 1150, 2800, 3500, 4950 }, { 80, 90, 120, 130, 140 }, { 0, -4, -20, -36, -60 } },
        { { 400, 1600, 2700, 3300, 4950 }, { 60, 80, 120, 150, 200 }, { 0, -24, -30, -35, -60 } },
        { { 350, 1700, 2700, 3700, 4950 }, { 50, 100, 120, 150, 200 }, { 0, -20, -30, -36, -60 } },
        { { 450, 800, 2830, 3500, 4950 },  { 70, 80, 100, 130, 135 }, { 0, -9, -16, -28, -55 } },
        { { 325, 700, 2530, 3500, 4950 },  { 50, 60, 170, 180, 200 }, { 0, -12, -30, -40, -64 } } };
    static const Formants sop[5] = {
        { { 800, 1150, 2900, 3900, 4950 }, { 80, 90, 120, 130, 140 }, { 0, -6, -32, -20, -50 } },
        { { 350, 2000, 2800, 3600, 4950 }, { 60, 100, 120, 150, 200 }, { 0, -20, -15, -40, -56 } },
        { { 270, 2140, 2950, 3900, 4950 }, { 60, 90, 100, 120, 120 }, { 0, -12, -26, -26, -44 } },
        { { 450, 800, 2830, 3800, 4950 },  { 70, 80, 100, 130, 135 }, { 0, -11, -22, -22, -50 } },
        { { 325, 700, 2700, 3800, 4950 },  { 50, 60, 170, 180, 200 }, { 0, -16, -35, -40, -60 } } };
    const int i = v == 'a' ? 0 : v == 'e' ? 1 : v == 'i' ? 2 : v == 'o' ? 3 : 4;
    return kind == 0 ? tenor[i] : (kind == 1 ? alto[i] : sop[i]);
}

inline Formants lerp (const Formants& a, const Formants& b, double t)
{
    Formants r;
    for (int k = 0; k < 5; ++k)
    {
        r.f[k] = a.f[k] + (b.f[k] - a.f[k]) * t;
        r.bw[k] = a.bw[k] + (b.bw[k] - a.bw[k]) * t;
        r.db[k] = a.db[k] + (b.db[k] - a.db[k]) * t;
    }
    return r;
}

struct VoiceSpec
{
    double dur = 1.0;
    int kind = 0;
    std::function<double (double)> f0;                 // Hz en el tiempo
    std::vector<std::pair<double, char>> vowels;       // (tiempo, vocal) — se interpola
    std::function<double (double)> amp;                // envolvente 0..1
    std::function<double (double)> breath = [] (double) { return 0.04; };  // ruido de aire 0..1
    double vibCents = 0.0, vibRate = 5.5, vibDelay = 0.3;
    double bright = 0.0;                               // dB extra en formantes altos (grito)
    double jitter = 0.004;
    int seed = 1;
};

inline Vec voice (const VoiceSpec& v)
{
    juce::Random r (v.seed);
    const int N = ns (v.dur);
    Vec out ((size_t) N, 0.0f);
    BQ fb[5], nb[5];
    double gains[5] {};
    double ph = r.nextDouble(), jit = 0.0, tilt = 0.0, vibPh = r.nextDouble() * twoPi;
    auto formantsAt = [&v] (double t)
    {
        const auto& vw = v.vowels;
        if (t <= vw.front().first) return vowel (vw.front().second, v.kind);
        for (size_t i = 1; i < vw.size(); ++i)
            if (t <= vw[i].first)
            {
                const double u = (t - vw[i - 1].first) / juce::jmax (1.0e-6, vw[i].first - vw[i - 1].first);
                const double s = u * u * (3.0 - 2.0 * u);
                return lerp (vowel (vw[i - 1].second, v.kind), vowel (vw[i].second, v.kind), s);
            }
        return vowel (vw.back().second, v.kind);
    };
    for (int n = 0; n < N; ++n)
    {
        const double t = (double) n / SR;
        if (n % 32 == 0)
        {
            const auto F = formantsAt (t);
            for (int k = 0; k < 5; ++k)
            {
                fb[k].set (BQ::BP, F.f[k], F.f[k] / F.bw[k]);
                nb[k].set (BQ::BP, F.f[k], F.f[k] / (F.bw[k] * 2.0));
                gains[k] = std::pow (10.0, (F.db[k] + (k >= 2 ? v.bright : 0.0)) / 20.0);
            }
            jit += 0.15 * ((r.nextDouble() * 2.0 - 1.0) - jit);
        }
        const double vibAmt = t < v.vibDelay ? 0.0 : juce::jmin (1.0, (t - v.vibDelay) / 0.4);
        vibPh += twoPi * v.vibRate / SR;
        const double f = v.f0 (t) * std::exp2 ((v.vibCents * vibAmt * std::sin (vibPh)) / 1200.0) * (1.0 + v.jitter * jit);
        const double inc = f / SR;
        ph += inc;
        if (ph >= 1.0) ph -= 1.0;
        // pulso glotal: sierra limitada en banda (polyBLEP) con inclinación espectral
        double saw = 2.0 * ph - 1.0;
        auto blep = [] (double p, double dt)
        {
            if (p < dt) { p /= dt; return p + p - p * p - 1.0; }
            if (p > 1.0 - dt) { p = (p - 1.0) / dt; return p * p + p + p + 1.0; }
            return 0.0;
        };
        saw -= blep (ph, inc);
        tilt += 0.35 * (-saw - tilt);
        const double a = v.amp (t);
        const double src = tilt * a;
        const double air = (r.nextDouble() * 2.0 - 1.0) * v.breath (t) * a;
        double y = 0.0;
        for (int k = 0; k < 5; ++k)
            y += gains[k] * (fb[k] ((float) src) * 6.0 + nb[k] ((float) air) * 4.0);
        out[(size_t) n] = (float) y;
    }
    dcBlock (out);
    return out;
}

inline double env (double t, double a, double hold, double rel)
{
    if (t < a) return t / a;
    if (t < a + hold) return 1.0;
    return std::exp (-(t - a - hold) / juce::jmax (1.0e-4, rel));
}

// Convierte una región en loop sin clic: mezcla el final del loop con lo que hay antes de su inicio.
inline void bakeLoop (std::vector<Vec>& ch, int ls, int le, int xf)
{
    xf = juce::jmin (xf, ls, (le - ls) / 2);
    for (auto& v : ch)
        for (int i = 0; i < xf; ++i)
        {
            const float w = (float) i / (float) xf;
            const size_t a = (size_t) (le - xf + i), b = (size_t) (ls - xf + i);
            v[a] = v[a] * (1.0f - w) + v[b] * w;
        }
}

//==============================================================================
// Aditiva de metales: sierra con brillo dependiente de la envolvente (el "blat" del metal).
inline Vec brass (double f, double dur, int players, double cents, int seed, double brightMax = 22.0, double fallAt = -1.0)
{
    juce::Random r (seed);
    const int N = ns (dur);
    Vec out ((size_t) N, 0.0f);
    for (int p = 0; p < players; ++p)
    {
        const double det = players > 1 ? cents * (2.0 * p / (players - 1) - 1.0) : 0.0;
        const double fp = f * std::exp2 (det / 1200.0);
        const int H = juce::jmin (48, (int) (SR * 0.45 / fp));
        double ph = r.nextDouble();
        const double delay = r.nextDouble() * 0.012;
        for (int n = 0; n < N; ++n)
        {
            const double t = (double) n / SR - delay;
            if (t < 0.0) continue;
            const double a = t < 0.025 ? t / 0.025 : std::exp (-(t - 0.025) * 1.2);
            const double b = 2.0 + brightMax * (t < 0.04 ? t / 0.04 : 0.55 + 0.45 * std::exp (-(t - 0.04) * 6.0));
            double fall = 0.0;
            if (fallAt > 0.0 && t > fallAt) fall = -2.5 * std::pow ((t - fallAt) / juce::jmax (0.01, dur - fallAt), 1.5);
            ph += fp * std::exp2 (fall / 12.0) / SR;
            ph -= std::floor (ph);
            double y = 0.0;
            for (int k = 1; k <= H; ++k)
                y += std::sin (twoPi * ph * k) * std::exp (-(double) k / b) / std::sqrt ((double) k);
            out[(size_t) n] += (float) (y * a / players);
        }
    }
    return out;
}

//==============================================================================
struct Rendered { std::vector<Vec> ch; float root = 60.0f; int loopStart = 0, loopEnd = 0; };

inline Rendered mono (Vec v, float root, float peak = 0.85f)
{
    normalize (v, peak);
    Rendered r; r.ch.push_back (std::move (v)); r.root = root;
    return r;
}

inline float rootOf (double hz) { return (float) (69.0 + 12.0 * std::log2 (hz / 440.0)); }

//==============================================================================
inline Rendered render (int id)
{
    juce::Random r (1000 + id);
    switch (id)
    {
        // ------------------------------------------------------------------ VOCES
        case S_HEY:
        {
            VoiceSpec v; v.dur = 0.55; v.kind = 0; v.bright = 9; v.seed = 11;
            v.f0 = [] (double t) { return 175.0 + 70.0 * juce::jmin (1.0, t / 0.12) - 60.0 * juce::jmax (0.0, t - 0.25); };
            v.vowels = { { 0.0, 'e' }, { 0.22, 'e' }, { 0.4, 'i' } };
            v.amp = [] (double t) { return t < 0.06 ? 0.0 : env (t - 0.06, 0.02, 0.22, 0.09); };
            v.breath = [] (double t) { return t < 0.07 ? 1.0 : 0.05; };
            auto h = voice (v);
            // "h" inicial: aire por los formantes de la e
            VoiceSpec hv = v; hv.amp = [] (double t) { return t < 0.07 ? std::sin (t / 0.07 * 3.14159) : 0.0; };
            hv.breath = [] (double) { return 1.0; }; hv.f0 = [] (double) { return 1.0; };
            addInto (h, voice (hv), 0.6f);
            softClip (h, 1.5f);
            return mono (h, 58.5f);   // la subida se asienta en ~240 Hz
        }
        case S_OYE:
        {
            VoiceSpec v; v.dur = 0.62; v.kind = 0; v.bright = 5; v.seed = 12;
            v.f0 = [] (double t) { return 150.0 + 40.0 * std::sin (juce::jmin (1.0, t / 0.45) * 3.14159); };
            v.vowels = { { 0.0, 'o' }, { 0.16, 'o' }, { 0.26, 'i' }, { 0.36, 'e' } };
            v.amp = [] (double t) { return env (t, 0.03, 0.42, 0.08); };
            v.vibCents = 20; v.vibDelay = 0.35;
            auto x = voice (v); softClip (x, 1.3f);
            return mono (x, rootOf (178.0));
        }
        case S_YEAH:
        {
            VoiceSpec v; v.dur = 0.8; v.kind = 0; v.bright = 6; v.seed = 13;
            v.f0 = [] (double t) { return 165.0 + 55.0 * juce::jmin (1.0, t / 0.18) - 70.0 * juce::jmax (0.0, t - 0.4); };
            v.vowels = { { 0.0, 'i' }, { 0.08, 'i' }, { 0.2, 'e' }, { 0.38, 'a' } };
            v.amp = [] (double t) { return env (t, 0.04, 0.5, 0.15); };
            v.vibCents = 25; v.vibDelay = 0.4;
            auto x = voice (v); softClip (x, 1.3f);
            return mono (x, 57.0f);
        }
        case S_EY:
        {
            VoiceSpec v; v.dur = 0.4; v.kind = 0; v.bright = 7; v.seed = 14;
            v.f0 = [] (double t) { return 200.0 + 30.0 * juce::jmin (1.0, t / 0.08); };
            v.vowels = { { 0.0, 'e' }, { 0.15, 'e' }, { 0.3, 'i' } };
            v.amp = [] (double t) { return env (t, 0.012, 0.2, 0.07); };
            auto x = voice (v); softClip (x, 1.6f);
            return mono (x, rootOf (225.0));
        }
        case S_UH:
        {
            VoiceSpec v; v.dur = 0.32; v.kind = 0; v.bright = 4; v.seed = 15;
            v.f0 = [] (double t) { return 140.0 - 40.0 * t; };
            v.vowels = { { 0.0, 'u' }, { 0.2, 'o' } };
            v.amp = [] (double t) { return env (t, 0.008, 0.12, 0.06); };
            v.breath = [] (double) { return 0.15; };
            auto x = voice (v); softClip (x, 2.0f);
            return mono (x, rootOf (135.0));
        }
        case S_CHOP_AH:
        case S_CHOP_OH:
        {
            VoiceSpec v; v.dur = 0.6; v.kind = 1; v.seed = 16 + id;
            v.f0 = [] (double) { return 220.0; };
            v.vowels = { { 0.0, id == S_CHOP_AH ? 'a' : 'o' } };
            v.amp = [] (double t) { return env (t, 0.01, 0.42, 0.08); };
            v.vibCents = 12; v.vibDelay = 0.25; v.jitter = 0.002;
            return mono (voice (v), 57.0f);   // A3
        }
        case S_HOOK:
        {
            // chop melódico femenino tipo hook de voz pitcheada: "ay - ye" con salto de quinta
            VoiceSpec v; v.dur = 0.7; v.kind = 2; v.bright = 3; v.seed = 18;
            v.f0 = [] (double t) { const double base = 440.0; return t < 0.28 ? base : base * std::exp2 ((t < 0.33 ? (t - 0.28) / 0.05 : 1.0) * 7.0 / 12.0); };
            v.vowels = { { 0.0, 'a' }, { 0.2, 'a' }, { 0.3, 'i' }, { 0.38, 'e' } };
            v.amp = [] (double t) { return env (t, 0.01, 0.55, 0.1); };
            v.vibCents = 18; v.vibDelay = 0.45; v.jitter = 0.002;
            auto x = voice (v);
            // brillo "pitcheado": un toque de saturación y aire
            softClip (x, 1.2f);
            return mono (x, 69.0f);
        }
        case S_CORO_AH:
        case S_CORO_OO:
        case S_VOZ_FEM:
        {
            const bool solo = id == S_VOZ_FEM;
            const int nv = solo ? 1 : 6;
            const double dur = 4.0;
            std::vector<Vec> ch (2, Vec ((size_t) ns (dur), 0.0f));
            for (int i = 0; i < nv; ++i)
            {
                VoiceSpec v; v.dur = dur; v.kind = solo ? 2 : 1; v.seed = 100 + id * 10 + i;
                const double det = solo ? 0.0 : (r.nextDouble() * 2.0 - 1.0) * 14.0;
                const double base = midiHz (solo ? 69.0 : 60.0) * std::exp2 (det / 1200.0);
                v.f0 = [base] (double) { return base; };
                v.vowels = { { 0.0, id == S_CORO_OO ? 'u' : 'a' } };
                v.amp = [] (double t) { return juce::jmin (1.0, t / 0.35); };
                v.breath = [solo] (double) { return solo ? 0.08 : 0.12; };
                v.vibCents = solo ? 30 : 10 + r.nextDouble() * 12; v.vibRate = 4.8 + r.nextDouble() * 1.2; v.vibDelay = solo ? 0.5 : 0.1;
                v.jitter = 0.003;
                auto x = voice (v);
                const float pan = nv > 1 ? (float) i / (float) (nv - 1) : 0.5f;
                for (size_t n = 0; n < x.size(); ++n)
                {
                    ch[0][n] += x[n] * std::cos (pan * 1.5708f);
                    ch[1][n] += x[n] * std::sin (pan * 1.5708f);
                }
            }
            float m = 1.0e-6f;
            for (auto& c : ch) for (auto x : c) m = juce::jmax (m, std::abs (x));
            for (auto& c : ch) for (auto& x : c) x *= 0.8f / m;
            Rendered out; out.ch = std::move (ch); out.root = solo ? 69.0f : 60.0f;
            out.loopStart = ns (1.2); out.loopEnd = ns (3.8);
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.5));
            return out;
        }
        case S_SUSPIRO:
        {
            VoiceSpec v; v.dur = 1.2; v.kind = 2; v.seed = 19;
            v.f0 = [] (double) { return 300.0; };
            v.vowels = { { 0.0, 'a' }, { 1.0, 'o' } };
            v.amp = [] (double t) { return std::sin (juce::jmin (1.0, t / 1.15) * 3.14159); };
            v.breath = [] (double) { return 1.0; };
            VoiceSpec w = v; w.amp = [] (double t) { return 0.15 * std::sin (juce::jmin (1.0, t / 1.15) * 3.14159); };
            w.breath = [] (double) { return 0.0; };
            auto x = voice (v); addInto (x, voice (w));
            return mono (x, rootOf (300.0), 0.7f);
        }

        // ------------------------------------------------------------------ PERCUSIÓN
        case S_TIMBAL:
        case S_TIMBAL_ALTO:
        {
            const double f = id == S_TIMBAL ? 330.0 : 470.0;
            Vec v ((size_t) ns (0.9), 0.0f);
            const double rat[] = { 1.0, 1.5, 1.98, 2.44, 2.9, 3.36 };
            const double amp[] = { 1.0, 0.6, 0.45, 0.3, 0.2, 0.12 };
            for (int k = 0; k < 6; ++k) mode (v, f * rat[k], amp[k], 0.45 / (1.0 + 0.3 * k), 0, r.nextDouble());
            // casco metálico
            mode (v, 3150, 0.22, 0.4); mode (v, 4720, 0.15, 0.3); mode (v, 6100, 0.08, 0.2);
            addInto (v, burst (0.03, 0.012, BQ (BQ::BP, 3500, 0.8), r), 0.8f);
            softClip (v, 1.4f);
            return mono (v, 60.0f);
        }
        case S_CASCARA:
        {
            Vec v ((size_t) ns (0.25), 0.0f);
            mode (v, 1900, 1.0, 0.06); mode (v, 2870, 0.6, 0.045); mode (v, 4300, 0.4, 0.03); mode (v, 820, 0.3, 0.05);
            addInto (v, burst (0.02, 0.006, BQ (BQ::HP, 2500, 0.7), r), 0.5f);
            return mono (v, 60.0f);
        }
        case S_CONGA:
        case S_BONGO:
        {
            const double f = id == S_CONGA ? 300.0 : 520.0;
            const double len = id == S_CONGA ? 0.7 : 0.45;
            Vec v ((size_t) ns (len), 0.0f);
            const double rat[] = { 1.0, 1.59, 2.14, 2.30, 2.65, 2.92 };
            const double amp[] = { 1.0, 0.45, 0.35, 0.25, 0.2, 0.12 };
            for (int k = 0; k < 6; ++k)
            {
                Vec m ((size_t) ns (len), 0.0f);
                mode (m, f * rat[k], amp[k], (k == 0 ? 0.42 : 0.16) * (id == S_CONGA ? 1.0 : 0.7));
                // bajada de afinación al golpe
                addInto (v, m);
            }
            addInto (v, burst (0.015, 0.006, BQ (BQ::LP, 1600, 0.7), r), 0.7f);
            softClip (v, 1.2f);
            return mono (v, 60.0f);
        }
        case S_CONGA_SLAP:
        {
            Vec v ((size_t) ns (0.3), 0.0f);
            const double f = 340.0;
            mode (v, f, 0.5, 0.08); mode (v, f * 1.59, 0.4, 0.06); mode (v, f * 2.65, 0.4, 0.05); mode (v, f * 4.1, 0.3, 0.04);
            addInto (v, burst (0.05, 0.02, BQ (BQ::BP, 2200, 0.9), r), 1.4f);
            softClip (v, 1.5f);
            return mono (v, 60.0f);
        }
        case S_TAMBORA:
        {
            Vec v ((size_t) ns (0.8), 0.0f);
            mode (v, 130, 1.0, 0.45); mode (v, 130 * 1.59, 0.4, 0.2); mode (v, 130 * 2.14, 0.25, 0.15);
            addInto (v, burst (0.02, 0.008, BQ (BQ::LP, 900, 0.7), r), 0.6f);
            // golpe de palo en el aro
            Vec stick ((size_t) ns (0.1), 0.0f);
            mode (stick, 2250, 0.5, 0.035); mode (stick, 3400, 0.3, 0.025);
            addInto (v, stick, 0.7f, ns (0.004));
            softClip (v, 1.3f);
            return mono (v, 60.0f);
        }
        case S_CENCERRO:
        {
            Vec v ((size_t) ns (0.6), 0.0f);
            const double fr[] = { 562, 845, 1350, 1685, 2420, 3300 };
            const double am[] = { 1.0, 0.9, 0.45, 0.35, 0.2, 0.12 };
            const double dc[] = { 0.4, 0.35, 0.22, 0.2, 0.12, 0.08 };
            for (int k = 0; k < 6; ++k) mode (v, fr[k], am[k], dc[k], 0, r.nextDouble());
            addInto (v, burst (0.01, 0.004, BQ (BQ::BP, 3000, 1.0), r), 0.4f);
            filt (v, BQ (BQ::BP, 900, 0.6));
            return mono (v, 60.0f);
        }
        case S_CLAVE:
        {
            Vec v ((size_t) ns (0.2), 0.0f);
            mode (v, 2480, 1.0, 0.07); mode (v, 2480 * 2.71, 0.12, 0.03); mode (v, 1210, 0.08, 0.04);
            return mono (v, 60.0f);
        }
        case S_GUIRA:
        {
            // raspado de güira dominicana: ruido agudo modulado por las estrías
            const int N = ns (0.26);
            Vec v = noise (N, r);
            BQ hp (BQ::HP, 3800, 0.7), pk (BQ::PK, 7000, 1.0, 6.0);
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                const double ridge = 0.5 + 0.5 * std::sin (twoPi * (160.0 + 120.0 * t) * t);
                const double e = std::sin (juce::jmin (1.0, t / 0.24) * 3.14159);
                v[(size_t) n] = pk (hp (v[(size_t) n])) * (float) (e * (0.35 + 0.65 * ridge * ridge));
            }
            return mono (v, 60.0f, 0.75f);
        }
        case S_MARACA:
        {
            const int N = ns (0.22);
            Vec v ((size_t) N, 0.0f);
            for (int g = 0; g < 160; ++g)
            {
                const double t = std::pow (r.nextDouble(), 1.6) * 0.14;
                Vec b = burst (0.006, 0.003, BQ (BQ::BP, 4500 + r.nextDouble() * 3000, 1.2), r);
                addInto (v, b, (float) (0.3 + r.nextDouble() * 0.7), ns (t));
            }
            v.resize ((size_t) N);
            return mono (v, 60.0f, 0.7f);
        }
        case S_PALMAS:
        {
            Vec v ((size_t) ns (0.45), 0.0f);
            const double offs[] = { 0.0, 0.009, 0.018, 0.029 };
            for (double o : offs) addInto (v, burst (0.03, 0.009, BQ (BQ::BP, 1150 + r.nextDouble() * 300, 1.4), r), 1.0f, ns (o));
            addInto (v, burst (0.35, 0.16, BQ (BQ::BP, 1400, 0.8), r), 0.35f, ns (0.03));
            v.resize ((size_t) ns (0.45));
            softClip (v, 1.5f);
            return mono (v, 60.0f);
        }
        case S_CAJA:
        case S_CAJA_POUNDER:
        {
            // caja del dembow clásico: cuerpo tonal + bordonera; POUNDER = más corta, más aguda y crujiente
            const bool p = id == S_CAJA_POUNDER;
            Vec v ((size_t) ns (0.5), 0.0f);
            Vec body ((size_t) ns (0.5), 0.0f);
            double ph = 0.0;
            for (size_t n = 0; n < body.size(); ++n)
            {
                const double t = (double) n / SR;
                const double f = (p ? 240.0 : 190.0) + 90.0 * std::exp (-t * 60.0);
                ph += f / SR;
                body[n] = (float) (std::sin (twoPi * ph) * std::exp (-t * (p ? 28.0 : 18.0)));
            }
            mode (body, p ? 410 : 330, 0.35, 0.1);
            addInto (v, body, 1.0f);
            Vec sn = burst (0.4, p ? 0.12 : 0.22, BQ (BQ::HP, p ? 2500 : 1800, 0.7), r);
            filt (sn, BQ (BQ::LP, p ? 11000 : 8500, 0.7));
            addInto (v, sn, p ? 1.1f : 0.8f);
            softClip (v, p ? 2.4f : 1.6f);
            if (p) filt (v, BQ (BQ::PK, 5200, 1.0, 5.0));
            return mono (v, 60.0f);
        }
        case S_PLATILLO:
        case S_REVERSO:
        {
            const double len = 3.0;
            std::vector<Vec> ch (2, Vec ((size_t) ns (len), 0.0f));
            for (int c = 0; c < 2; ++c)
            {
                juce::Random rr (500 + c);
                for (int k = 0; k < 70; ++k)
                {
                    const double f = 340.0 * std::pow (30.0, rr.nextDouble());
                    mode (ch[(size_t) c], f, 0.15 * (0.4 + rr.nextDouble()), 1.2 + rr.nextDouble() * 1.8, 0, rr.nextDouble() * twoPi);
                }
                addInto (ch[(size_t) c], burst (len, 1.8, BQ (BQ::HP, 5500, 0.6), rr), 0.5f);
                filt (ch[(size_t) c], BQ (BQ::HP, 400, 0.7));
            }
            if (id == S_REVERSO)
                for (auto& c : ch) { c.resize ((size_t) ns (2.4)); std::reverse (c.begin(), c.end()); fadeIn (c, 0.3); fadeOut (c, 0.01); }
            float m = 1.0e-6f;
            for (auto& c : ch) for (auto x : c) m = juce::jmax (m, std::abs (x));
            for (auto& c : ch) for (auto& x : c) x *= 0.8f / m;
            Rendered out; out.ch = std::move (ch); out.root = 60.0f;
            return out;
        }

        // ------------------------------------------------------------------ INSTRUMENTOS
        case S_NYLON:
        {
            auto v = pluck (midiHz (48), 3.5, 0.32f, 0.18f, 3.6, r);
            filt (v, BQ (BQ::PK, 110, 1.2, 5.0)); filt (v, BQ (BQ::PK, 230, 1.5, 3.0)); filt (v, BQ (BQ::LP, 5500, 0.7));
            return mono (v, 48.0f);
        }
        case S_CUATRO:
        {
            // cuatro puertorriqueño: cursos dobles de acero (unísono + octava), brillante y cantarín
            const double f = midiHz (60);
            auto v = pluck (f, 2.8, 0.82f, 0.12f, 2.6, r);
            addInto (v, pluck (f * std::exp2 (6.0 / 1200.0), 2.8, 0.8f, 0.14f, 2.4, r), 0.9f, ns (0.006));
            addInto (v, pluck (f * 2.0 * std::exp2 (-4.0 / 1200.0), 2.8, 0.85f, 0.2f, 1.8, r), 0.45f, ns (0.011));
            filt (v, BQ (BQ::PK, 2600, 1.0, 4.0)); filt (v, BQ (BQ::PK, 420, 1.2, 3.0)); filt (v, BQ (BQ::HP, 120, 0.7));
            return mono (v, 60.0f);
        }
        case S_TRES:
        {
            const double f = midiHz (60);
            auto v = pluck (f, 2.6, 0.75f, 0.13f, 2.2, r);
            addInto (v, pluck (f * std::exp2 (9.0 / 1200.0), 2.6, 0.72f, 0.15f, 2.0, r), 0.85f, ns (0.004));
            addInto (v, pluck (f * 0.5, 2.6, 0.65f, 0.2f, 2.4, r), 0.35f, ns (0.008));
            filt (v, BQ (BQ::PK, 1800, 1.2, 4.0)); filt (v, BQ (BQ::PK, 300, 1.0, 2.0)); filt (v, BQ (BQ::LP, 7000, 0.7));
            return mono (v, 60.0f);
        }
        case S_ARPA:
        {
            auto v = pluck (midiHz (60), 4.0, 0.45f, 0.5f, 5.0, r);
            filt (v, BQ (BQ::PK, 300, 1.0, 3.0));
            return mono (v, 60.0f);
        }
        case S_PIZZ:
        {
            Vec v;
            for (int i = 0; i < 3; ++i)
                addInto (v, pluck (midiHz (60) * std::exp2 ((i - 1) * 7.0 / 1200.0), 1.3, 0.28f, 0.3f, 0.7, r), 0.6f, ns (0.004 * i));
            filt (v, BQ (BQ::PK, 280, 1.0, 5.0)); filt (v, BQ (BQ::PK, 900, 1.5, 3.0)); filt (v, BQ (BQ::LP, 4000, 0.7));
            return mono (v, 60.0f);
        }
        case S_MARIMBA:
        {
            const double f = midiHz (60);
            Vec v ((size_t) ns (2.0), 0.0f);
            mode (v, f, 1.0, 1.4); mode (v, f * 3.99, 0.32, 0.4); mode (v, f * 10.65, 0.1, 0.12); mode (v, f * 2.0, 0.05, 0.6);
            addInto (v, burst (0.006, 0.002, BQ (BQ::BP, 3200, 1.0), r), 0.25f);
            return mono (v, 60.0f);
        }
        case S_STEEL:
        {
            const double f = midiHz (72);
            Vec v ((size_t) ns (2.2), 0.0f);
            const double rat[] = { 1.0, 2.01, 2.99, 4.03, 5.1, 6.3 };
            const double am[] = { 1.0, 0.75, 0.35, 0.18, 0.1, 0.06 };
            const double dc[] = { 1.6, 1.1, 0.7, 0.45, 0.25, 0.15 };
            for (int k = 0; k < 6; ++k) mode (v, f * rat[k], am[k], dc[k], 0, r.nextDouble());
            addInto (v, burst (0.01, 0.004, BQ (BQ::BP, 2500, 1.0), r), 0.2f);
            softClip (v, 1.2f);
            return mono (v, 72.0f);
        }
        case S_KALIMBA:
        {
            const double f = midiHz (72);
            Vec v ((size_t) ns (2.0), 0.0f);
            mode (v, f, 1.0, 1.7); mode (v, f * 6.27, 0.22, 0.22); mode (v, f * 17.6, 0.06, 0.05); mode (v, f * 2.0, 0.04, 0.5);
            addInto (v, burst (0.008, 0.003, BQ (BQ::BP, 1800, 1.0), r), 0.15f);
            return mono (v, 72.0f);
        }
        case S_PIANO:
        {
            const double f = midiHz (60), B = 0.0004;
            Vec v ((size_t) ns (4.0), 0.0f);
            const double strings[] = { 0.0, 0.9, -0.7 };
            for (double c : strings)
                for (int k = 1; k <= 40; ++k)
                {
                    const double fk = f * k * std::sqrt (1.0 + B * k * k) * std::exp2 (c / 1200.0);
                    const double a = std::abs (std::sin (3.14159 * k / 7.0)) / std::pow ((double) k, 0.9) * std::exp (-k / 22.0);
                    mode (v, fk, a / 3.0, 4.2 / (1.0 + 0.18 * k), 0, r.nextDouble() * twoPi);
                }
            addInto (v, burst (0.01, 0.004, BQ (BQ::LP, 1500, 0.7), r), 0.3f);
            return mono (v, 60.0f);
        }
        case S_RHODES:
        {
            const double f = midiHz (60);
            Vec v ((size_t) ns (3.5), 0.0f);
            mode (v, f, 1.0, 3.6); mode (v, f * 2.0, 0.12, 1.6); mode (v, f * 3.0, 0.04, 0.8);
            mode (v, f * 7.05, 0.22, 0.22); mode (v, f * 10.4, 0.06, 0.1);
            for (auto& x : v) x = std::tanh (1.4f * x + 0.25f) - std::tanh (0.25f);   // la "mordida" de la pastilla
            dcBlock (v);
            return mono (v, 60.0f);
        }
        case S_CAMPANA:
        {
            const double p = midiHz (60);
            Vec v ((size_t) ns (5.0), 0.0f);
            const double rat[] = { 0.5, 1.0, 1.2, 1.5, 2.0, 2.5, 3.0, 4.2 };
            const double am[] = { 0.5, 0.8, 0.5, 0.35, 1.0, 0.3, 0.22, 0.12 };
            const double dc[] = { 6.0, 4.0, 3.5, 2.5, 2.2, 1.3, 1.0, 0.6 };
            for (int k = 0; k < 8; ++k) mode (v, p * rat[k] * (1.0 + 0.002 * (r.nextDouble() - 0.5)), am[k], dc[k], 0, r.nextDouble() * twoPi);
            return mono (v, 72.0f);   // se percibe en la "nominal" (2× la prima)
        }
        case S_METALES:
        {
            const double f = midiHz (60);
            auto v = brass (f, 0.75, 4, 9.0, 31, 20.0, 0.5);
            addInto (v, brass (f * 2.0, 0.75, 2, 7.0, 32, 16.0, 0.5), 0.45f);
            addInto (v, brass (f * 1.4983, 0.75, 2, 7.0, 33, 16.0, 0.5), 0.35f);   // quinta
            fadeOut (v, 0.05);
            softClip (v, 1.6f);
            return mono (v, 60.0f);
        }
        case S_SAXO:
        {
            // saxo tenor: sierra con formantes de caña + aire, vibrato al final
            VoiceSpec vs; vs.dur = 1.6; vs.kind = 0; vs.seed = 41; vs.bright = 6;
            vs.f0 = [] (double t) { return midiHz (55) * std::exp2 ((t < 0.05 ? -0.5 * (1.0 - t / 0.05) : 0.0) / 12.0); };
            vs.vowels = { { 0.0, 'o' }, { 0.3, 'a' } };
            vs.amp = [] (double t) { return env (t, 0.04, 1.2, 0.2); };
            vs.breath = [] (double) { return 0.25; };
            vs.vibCents = 28; vs.vibRate = 5.2; vs.vibDelay = 0.6;
            auto v = voice (vs);
            softClip (v, 2.2f);
            filt (v, BQ (BQ::PK, 1500, 1.0, 4.0));
            return mono (v, 55.0f);
        }
        case S_ORQUESTA:
        {
            const double f = midiHz (60);
            Vec v;
            const double tones[] = { 0, 7, 12, 15, 19 };
            for (double tt : tones) addInto (v, brass (f * std::exp2 (tt / 12.0), 1.4, 2, 10.0, 60 + (int) tt, 14.0), 0.3f);
            // cuerdas: sierras desafinadas y filtradas
            Vec str ((size_t) ns (1.4), 0.0f);
            for (double tt : tones)
                for (int k = 0; k < 3; ++k)
                {
                    double ph = r.nextDouble();
                    const double fk = f * std::exp2 (tt / 12.0) * std::exp2 ((k - 1) * 8.0 / 1200.0);
                    for (size_t n = 0; n < str.size(); ++n)
                    {
                        ph += fk / SR; ph -= std::floor (ph);
                        const double t = (double) n / SR;
                        str[n] += (float) ((2.0 * ph - 1.0) * env (t, 0.005, 0.05, 0.35) * 0.06);
                    }
                }
            filt (str, BQ (BQ::LP, 3500, 0.7));
            addInto (v, str);
            Vec timp ((size_t) ns (1.4), 0.0f);
            const double tf = midiHz (36);
            mode (timp, tf, 1.0, 1.2); mode (timp, tf * 1.5, 0.5, 0.8); mode (timp, tf * 1.99, 0.35, 0.6); mode (timp, tf * 2.44, 0.2, 0.4);
            addInto (v, timp, 0.6f);
            addInto (v, burst (1.2, 0.6, BQ (BQ::HP, 3000, 0.6), r), 0.15f);
            fadeOut (v, 0.15);
            softClip (v, 1.4f);
            return mono (v, 60.0f);
        }
        case S_FLAUTA:
        {
            const double f = midiHz (72), dur = 3.0;
            const int N = ns (dur);
            Vec v ((size_t) N, 0.0f);
            BQ breathBP (BQ::BP, f, 6.0), hiss (BQ::HP, 3000, 0.7);
            double ph = 0.0, vib = 0.0;
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                const double va = t < 0.4 ? 0.0 : juce::jmin (1.0, (t - 0.4) / 0.5);
                vib += twoPi * 5.0 / SR;
                ph += f * std::exp2 (14.0 * va * std::sin (vib) / 1200.0) / SR;
                ph -= std::floor (ph);
                const double a = juce::jmin (1.0, t / 0.07);
                const double tone = std::sin (twoPi * ph) + 0.18 * std::sin (2.0 * twoPi * ph) + 0.07 * std::sin (3.0 * twoPi * ph);
                const float nz = r.nextFloat() * 2.0f - 1.0f;
                const double chiff = t < 0.06 ? (1.0 - t / 0.06) : 0.0;
                v[(size_t) n] = (float) (a * (tone * 0.8 + breathBP (nz) * 1.5 + hiss (nz) * 0.04) + chiff * hiss (nz) * 0.4);
            }
            Rendered out = mono (v, 72.0f, 0.8f);
            out.loopStart = ns (1.2); out.loopEnd = ns (2.8);
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.3));
            return out;
        }
        case S_GOTA:
        {
            const double f = midiHz (72);
            Vec v ((size_t) ns (0.5), 0.0f);
            double ph = 0.0;
            for (size_t n = 0; n < v.size(); ++n)
            {
                const double t = (double) n / SR;
                ph += f * (1.0 + 1.5 * (1.0 - std::exp (-t * 40.0))) / SR;
                v[n] = (float) (std::sin (twoPi * ph) * std::exp (-t * 14.0) * juce::jmin (1.0, t / 0.002));
            }
            return mono (v, 72.0f + 12.0f * 1.2f);
        }

        // ------------------------------------------------------------------ FX
        case S_SIRENA:
        {
            // sirena dub/dancehall: "uii-uii-uii" con subida general
            const double dur = 3.2;
            const int N = ns (dur);
            Vec v ((size_t) N, 0.0f);
            double ph = 0.0;
            const double rate = 5.0;   // ciclos por segundo (el loop dura 10 ciclos exactos)
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                const double lfo = std::fmod (t * rate, 1.0);
                const double f = 620.0 * std::exp2 (1.1 * lfo);
                ph += f / SR; ph -= std::floor (ph);
                const double sq = std::tanh (5.0 * std::sin (twoPi * ph));
                v[(size_t) n] = (float) (sq * juce::jmin (1.0, t / 0.02));
            }
            filt (v, BQ (BQ::LP, 4500, 0.7)); filt (v, BQ (BQ::HP, 300, 0.7));
            Rendered out = mono (v, 60.0f, 0.7f);
            out.loopStart = ns (0.2);   // 7 ciclos exactos de la sirena
            out.loopEnd = out.loopStart + juce::roundToInt (SR * 7.0 / rate);
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.01));
            return out;
        }
        case S_BOCINA:
        {
            // bocina de fiesta (air horn): tres trompetas casi al unísono + tercera, con aleteo
            const double dur = 1.3;
            const int N = ns (dur);
            Vec v ((size_t) N, 0.0f);
            const double fr[] = { 440.0, 446.0, 554.4, 660.0 };
            const double am[] = { 1.0, 0.8, 0.6, 0.35 };
            double ph[4] { 0, 0.3, 0.6, 0.1 };
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                const double a = env (t, 0.02, 1.05, 0.06) * (1.0 + 0.12 * std::sin (twoPi * 28.0 * t));
                const double bend = t < 0.06 ? -1.0 * (1.0 - t / 0.06) : -0.15 * juce::jmax (0.0, t - 0.9);
                double y = 0.0;
                for (int k = 0; k < 4; ++k)
                {
                    ph[k] += fr[k] * std::exp2 (bend / 12.0) / SR; ph[k] -= std::floor (ph[k]);
                    y += am[k] * (2.0 * ph[k] - 1.0);
                }
                v[(size_t) n] = (float) (y * a);
            }
            softClip (v, 2.5f);
            filt (v, BQ (BQ::PK, 1800, 1.0, 6.0)); filt (v, BQ (BQ::HP, 250, 0.7)); filt (v, BQ (BQ::LP, 6000, 0.7));
            return mono (v, 69.0f);
        }
        case S_LASER:
        {
            Vec v ((size_t) ns (0.4), 0.0f);
            double ph = 0.0, mph = 0.0;
            for (size_t n = 0; n < v.size(); ++n)
            {
                const double t = (double) n / SR;
                const double f = 150.0 + 3800.0 * std::exp (-t * 14.0);
                mph += f * 1.5 / SR;
                ph += f / SR;
                v[n] = (float) (std::sin (twoPi * ph + 2.5 * std::exp (-t * 8.0) * std::sin (twoPi * mph)) * std::exp (-t * 7.0));
            }
            return mono (v, 60.0f);
        }
        case S_SUBIDA:
        case S_BAJADA:
        {
            const bool up = id == S_SUBIDA;
            const double dur = up ? 4.0 : 2.5;
            const int N = ns (dur);
            std::vector<Vec> ch (2, Vec ((size_t) N, 0.0f));
            for (int c = 0; c < 2; ++c)
            {
                juce::Random rr (700 + c + id);
                BQ bp;
                double ph = 0.0;
                for (int n = 0; n < N; ++n)
                {
                    const double u = (double) n / N;
                    const double k = up ? u : 1.0 - u;
                    if (n % 32 == 0) bp.set (BQ::BP, 200.0 * std::pow (40.0, k), 2.0);
                    const double a = up ? std::pow (u, 1.6) : std::pow (1.0 - u, 1.3);
                    ph += (up ? 110.0 * std::pow (4.0, u) : 400.0 * std::pow (0.1, u)) / SR; ph -= std::floor (ph);
                    ch[(size_t) c][(size_t) n] = (float) ((bp (rr.nextFloat() * 2.0f - 1.0f) * 2.5 + (2.0 * ph - 1.0) * 0.15) * a);
                }
            }
            for (auto& x : ch) fadeOut (x, 0.02);
            float m = 1.0e-6f;
            for (auto& x : ch) for (auto y : x) m = juce::jmax (m, std::abs (y));
            for (auto& x : ch) for (auto& y : x) y *= 0.8f / m;
            Rendered out; out.ch = std::move (ch);
            return out;
        }
        case S_IMPACTO:
        {
            Vec v ((size_t) ns (3.0), 0.0f);
            double ph = 0.0;
            for (size_t n = 0; n < v.size(); ++n)
            {
                const double t = (double) n / SR;
                ph += (28.0 + 40.0 * std::exp (-t * 3.0)) / SR;
                v[n] = (float) (std::sin (twoPi * ph) * std::exp (-t * 1.4));
            }
            mode (v, 110, 0.6, 0.15);
            addInto (v, burst (0.5, 0.25, BQ (BQ::LP, 3000, 0.7), r), 0.5f);
            addInto (v, burst (2.5, 1.6, BQ (BQ::BP, 600, 0.5), r), 0.12f, ns (0.02));
            softClip (v, 1.8f);
            v.resize ((size_t) ns (3.0));
            return mono (v, 60.0f);
        }
        case S_SCRATCH:
        {
            // scratch de DJ sobre un "ah": adelante-atrás con la mano
            VoiceSpec vs; vs.dur = 0.6; vs.kind = 1; vs.seed = 51; vs.bright = 4;
            vs.f0 = [] (double) { return 260.0; };
            vs.vowels = { { 0.0, 'a' }, { 0.3, 'e' } };
            vs.amp = [] (double t) { return env (t, 0.005, 0.5, 0.1); };
            auto src = voice (vs);
            const int N = ns (0.48);
            Vec v ((size_t) N, 0.0f);
            const double keys[][2] = { { 0.0, 0.0 }, { 0.1, 0.22 }, { 0.17, 0.06 }, { 0.29, 0.34 }, { 0.38, 0.1 }, { 0.48, 0.12 } };
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                int k = 0;
                while (k < 4 && t > keys[k + 1][0]) ++k;
                const double u = (t - keys[k][0]) / (keys[k + 1][0] - keys[k][0]);
                const double s = 0.5 - 0.5 * std::cos (u * 3.14159);
                const double pos = (keys[k][1] + (keys[k + 1][1] - keys[k][1]) * s) * SR;
                const int i0 = juce::jlimit (0, (int) src.size() - 2, (int) pos);
                const float fr = (float) (pos - i0);
                v[(size_t) n] = src[(size_t) i0] * (1.0f - fr) + src[(size_t) i0 + 1] * fr;
            }
            filt (v, BQ (BQ::HP, 150, 0.7));
            return mono (v, 60.0f);
        }
        case S_SILBATO:
        {
            const int N = ns (0.75);
            Vec v ((size_t) N, 0.0f);
            BQ bp (BQ::BP, 3000, 3.0);
            double ph = 0.0, roll = 0.0;
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                roll += twoPi * (26.0 + 4.0 * r.nextDouble()) / SR;
                const double f = 2950.0 + 260.0 * std::sin (roll);
                ph += f / SR; ph -= std::floor (ph);
                const double a = env (t, 0.02, 0.6, 0.04) * (0.6 + 0.4 * std::sin (roll));
                v[(size_t) n] = (float) ((std::sin (twoPi * ph) + bp (r.nextFloat() * 2.0f - 1.0f) * 0.6) * a);
            }
            return mono (v, 60.0f, 0.7f);
        }
        case S_RADIO:
        {
            const double dur = 3.0;
            const int N = ns (dur);
            Vec v ((size_t) N, 0.0f);
            BQ lp (BQ::LP, 3500, 0.7), bp (BQ::BP, 1200, 1.5);
            double ph = 0.0;
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                const double f = 900.0 + 700.0 * std::sin (twoPi * 0.33 * t) + 300.0 * std::sin (twoPi * 1.7 * t);
                ph += f / SR; ph -= std::floor (ph);
                const float nz = r.nextFloat() * 2.0f - 1.0f;
                const double crackle = r.nextDouble() < 0.002 ? (r.nextDouble() * 2.0 - 1.0) * 3.0 : 0.0;
                v[(size_t) n] = (float) (lp (nz) * 0.6 + std::sin (twoPi * ph) * 0.18 * (0.5 + 0.5 * std::sin (twoPi * 0.5 * t)) + bp ((float) crackle));
            }
            Rendered out = mono (v, 60.0f, 0.6f);
            out.loopStart = ns (0.5); out.loopEnd = ns (2.9);
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.4));
            return out;
        }

        // ------------------------------------------------------------------ TEXTURAS (estéreo, en loop)
        case S_VINILO:
        case S_CINTA:
        case S_LLUVIA:
        case S_OLAS:
        case S_VIENTO:
        {
            const double dur = id == S_OLAS || id == S_VIENTO ? 7.0 : 4.5;
            const int N = ns (dur);
            std::vector<Vec> ch (2, Vec ((size_t) N, 0.0f));
            for (int c = 0; c < 2; ++c)
            {
                juce::Random rr (900 + id * 3 + c);
                auto& v = ch[(size_t) c];
                if (id == S_VINILO)
                {
                    BQ hp (BQ::HP, 1500, 0.7);
                    for (auto& x : v) x = hp (rr.nextFloat() * 2.0f - 1.0f) * 0.03f;
                    for (int k = 0; k < (int) (dur * 45); ++k)
                    {
                        const int at = rr.nextInt (N - ns (0.01));
                        const bool pop = rr.nextFloat() < 0.06f;
                        Vec b = burst (pop ? 0.006 : 0.0015, pop ? 0.003 : 0.0007, BQ (BQ::BP, pop ? 900 : 2500 + rr.nextFloat() * 3500, 0.8), rr);
                        addInto (v, b, (pop ? 0.9f : 0.25f + 0.5f * rr.nextFloat()) * (rr.nextBool() ? 1.0f : -1.0f), at);
                    }
                    v.resize ((size_t) N);
                }
                else if (id == S_CINTA)
                {
                    BQ lp (BQ::LP, 9000, 0.7), hp (BQ::HP, 400, 0.7);
                    for (int n = 0; n < N; ++n)
                    {
                        const double t = (double) n / SR;
                        v[(size_t) n] = hp (lp (rr.nextFloat() * 2.0f - 1.0f)) * (float) (0.6 + 0.1 * std::sin (twoPi * 0.7 * t));
                    }
                }
                else if (id == S_LLUVIA)
                {
                    BQ lp (BQ::LP, 1800, 0.7);
                    for (auto& x : v) x = lp (rr.nextFloat() * 2.0f - 1.0f) * 0.35f;
                    for (int k = 0; k < (int) (dur * 500); ++k)
                    {
                        const int at = rr.nextInt (N - ns (0.02));
                        Vec d ((size_t) ns (0.02), 0.0f);
                        mode (d, 2000 + rr.nextDouble() * 5000, 0.05 + 0.15 * rr.nextDouble(), 0.006 + 0.01 * rr.nextDouble());
                        addInto (v, d, 1.0f, at);
                    }
                    v.resize ((size_t) N);
                }
                else if (id == S_OLAS)
                {
                    BQ lp;
                    float pink = 0.0f;
                    for (int n = 0; n < N; ++n)
                    {
                        const double t = (double) n / SR;
                        const double ph = std::fmod (t / 3.5 + c * 0.13, 1.0);   // dos olas por loop
                        const double sw = ph < 0.55 ? std::pow (ph / 0.55, 2.0) : std::exp (-(ph - 0.55) * 5.0);
                        if (n % 64 == 0) lp.set (BQ::LP, 300.0 + 3500.0 * sw, 0.6);
                        pink = 0.97f * pink + 0.03f * (rr.nextFloat() * 2.0f - 1.0f) * 6.0f;
                        v[(size_t) n] = lp ((float) ((rr.nextFloat() * 2.0f - 1.0f) * 0.5 + pink)) * (float) (0.2 + 0.8 * sw);
                    }
                }
                else   // viento
                {
                    BQ bp;
                    double g = 0.5, gt = 0.5, cf = 500;
                    for (int n = 0; n < N; ++n)
                    {
                        if (n % 4800 == 0) gt = 0.25 + 0.75 * rr.nextDouble();
                        g += (gt - g) * 0.00004;
                        if (n % 64 == 0) { cf = 300.0 + 700.0 * g; bp.set (BQ::BP, cf, 3.0); }
                        v[(size_t) n] = bp (rr.nextFloat() * 2.0f - 1.0f) * (float) g * 3.0f;
                    }
                }
            }
            float m = 1.0e-6f;
            for (auto& x : ch) for (auto y : x) m = juce::jmax (m, std::abs (y));
            for (auto& x : ch) for (auto& y : x) y *= 0.6f / m;
            Rendered out; out.ch = std::move (ch); out.root = 60.0f;
            out.loopStart = ns (0.8); out.loopEnd = N - ns (0.1);
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.7));
            return out;
        }
        // ------------------------------------------------------------------ MEXA
        case S_REQUINTO:
        {
            // requinto sierreño: cuerdas cortas y brillantes, ataque de púa marcado
            const double f = midiHz (60);
            auto v = pluck (f, 2.2, 0.78f, 0.11f, 1.7, r);
            addInto (v, pluck (f * std::exp2 (4.0 / 1200.0), 2.2, 0.75f, 0.13f, 1.5, r), 0.35f, ns (0.003));
            filt (v, BQ (BQ::PK, 2800, 1.0, 5.0)); filt (v, BQ (BQ::PK, 250, 1.2, 3.0)); filt (v, BQ (BQ::HP, 110, 0.7));
            addInto (v, burst (0.006, 0.002, BQ (BQ::BP, 4000, 1.0), r), 0.15f);
            return mono (v, 60.0f);
        }
        case S_DOCE:
        {
            // docerola: cada curso con su octava, rasgueo con un pelo de desfase
            const double f = midiHz (48);
            Vec v;
            addInto (v, pluck (f, 3.2, 0.6f, 0.14f, 2.8, r), 1.0f);
            addInto (v, pluck (f * 2.0 * std::exp2 (-5.0 / 1200.0), 3.2, 0.85f, 0.18f, 2.0, r), 0.7f, ns (0.009));
            addInto (v, pluck (f * std::exp2 (7.0 / 1200.0), 3.2, 0.62f, 0.16f, 2.6, r), 0.6f, ns (0.004));
            filt (v, BQ (BQ::PK, 3200, 1.0, 4.0)); filt (v, BQ (BQ::PK, 180, 1.2, 3.0)); filt (v, BQ (BQ::HP, 70, 0.7));
            return mono (v, 48.0f);
        }
        case S_TOLOLOCHE:
        {
            // contrabajo pulsado: grave, redondo, con el "tok" del dedo
            const double f = midiHz (36);
            auto v = pluck (f, 2.5, 0.22f, 0.3f, 1.6, r);
            filt (v, BQ (BQ::PK, 90, 1.0, 5.0)); filt (v, BQ (BQ::PK, 700, 1.5, 3.0)); filt (v, BQ (BQ::LP, 2500, 0.7));
            addInto (v, burst (0.01, 0.004, BQ (BQ::BP, 900, 1.2), r), 0.2f);
            softClip (v, 1.3f);
            return mono (v, 36.0f);
        }
        case S_TUBA:
        {
            // tuba de banda: sopla con poco brillo y mucho cuerpo
            const double f = midiHz (36);
            auto v = brass (f, 0.9, 2, 5.0, 71, 9.0);
            filt (v, BQ (BQ::PK, 220, 1.0, 4.0)); filt (v, BQ (BQ::LP, 2200, 0.7));
            fadeOut (v, 0.08);
            softClip (v, 1.4f);
            return mono (v, 36.0f);
        }
        case S_TROMPETA:
        {
            // trompeta de mariachi: brillante, vibrato ancho; loop sostenido de 6 ciclos de vibrato
            const double f = midiHz (67), dur = 1.8, vr = 6.0;
            const int N = ns (dur);
            Vec v ((size_t) N, 0.0f);
            double ph = 0.0;
            const int H = juce::jmin (40, (int) (SR * 0.45 / (f * 1.05)));
            for (int n = 0; n < N; ++n)
            {
                const double t = (double) n / SR;
                const double vib = t < 0.2 ? 0.0 : 28.0 * std::sin (twoPi * vr * (t - 0.2));
                const double scoop = t < 0.05 ? -60.0 * (1.0 - t / 0.05) : 0.0;
                ph += f * std::exp2 ((vib + scoop) / 1200.0) / SR; ph -= std::floor (ph);
                const double a = juce::jmin (1.0, t / 0.03);
                const double br = 5.0 + 20.0 * (t < 0.06 ? t / 0.06 : 0.8 + 0.2 * std::exp (-(t - 0.06) * 4.0));
                double y = 0.0;
                for (int k = 1; k <= H; ++k) y += std::sin (twoPi * ph * k) * std::exp (-(double) k / br) / std::pow ((double) k, 0.35);
                v[(size_t) n] = (float) (y * a);
            }
            filt (v, BQ (BQ::PK, 1400, 0.9, 5.0)); filt (v, BQ (BQ::HP, 200, 0.7));
            softClip (v, 1.6f);
            Rendered out = mono (v, 67.0f, 0.8f);
            out.loopStart = ns (0.2 + 1.0 / vr * 2.0); out.loopEnd = out.loopStart + juce::roundToInt (SR * 6.0 / vr);
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.05));
            return out;
        }
        case S_ACORDEON:
        {
            // acordeón norteño: tres lengüetas (una afinada, dos "musette" desafinadas), fuelle que respira
            const double f = midiHz (60), dur = 2.6;
            const int N = ns (dur);
            std::vector<Vec> ch (2, Vec ((size_t) N, 0.0f));
            const double det[] = { 0.0, 14.0, -11.0 };
            for (int reed = 0; reed < 3; ++reed)
            {
                double ph = r.nextDouble();
                const double fr = f * std::exp2 (det[reed] / 1200.0);
                const int H = juce::jmin (36, (int) (SR * 0.45 / fr));
                for (int n = 0; n < N; ++n)
                {
                    const double t = (double) n / SR;
                    ph += fr / SR; ph -= std::floor (ph);
                    double y = 0.0;
                    for (int k = 1; k <= H; ++k) y += std::sin (twoPi * ph * k) * std::sin (3.14159 * k * 0.22) / k;   // pulso estrecho
                    const double a = juce::jmin (1.0, t / 0.04) * (1.0 + 0.04 * std::sin (twoPi * 0.5 * t));
                    const float pan = reed == 0 ? 0.5f : (reed == 1 ? 0.2f : 0.8f);
                    ch[0][(size_t) n] += (float) (y * a) * std::cos (pan * 1.5708f);
                    ch[1][(size_t) n] += (float) (y * a) * std::sin (pan * 1.5708f);
                }
            }
            for (auto& c : ch) { filt (c, BQ (BQ::PK, 1100, 1.0, 4.0)); filt (c, BQ (BQ::HP, 150, 0.7)); filt (c, BQ (BQ::LP, 6000, 0.7)); }
            float m = 1.0e-6f;
            for (auto& c : ch) for (auto x : c) m = juce::jmax (m, std::abs (x));
            for (auto& c : ch) for (auto& x : c) x *= 0.8f / m;
            Rendered out; out.ch = std::move (ch); out.root = 60.0f;
            out.loopStart = ns (0.4); out.loopEnd = ns (2.4);   // 2 s = 1 ciclo de fuelle
            bakeLoop (out.ch, out.loopStart, out.loopEnd, ns (0.3));
            return out;
        }
        case S_GUIRO:
        {
            // güiro de cumbia: raspado de ida (largo) con dientes que se aceleran
            const int N = ns (0.32);
            Vec v ((size_t) N, 0.0f);
            double t = 0.0;
            int k = 0;
            while (t < 0.24)
            {
                Vec tick ((size_t) ns (0.008), 0.0f);
                mode (tick, 2400 + 600 * r.nextDouble(), 0.6, 0.006);
                mode (tick, 4100 + 900 * r.nextDouble(), 0.4, 0.004);
                addInto (tick, burst (0.004, 0.0015, BQ (BQ::BP, 3500, 1.0), r), 0.5f);
                addInto (v, tick, (float) (0.6 + 0.4 * std::sin (3.14159 * t / 0.24)), ns (t));
                t += 0.0105 - 0.004 * (t / 0.24) + 0.0008 * r.nextDouble();
                ++k;
            }
            v.resize ((size_t) N);
            filt (v, BQ (BQ::HP, 900, 0.7));
            return mono (v, 60.0f, 0.75f);
        }
        default: break;
    }
    return mono (Vec ((size_t) 64, 0.0f), 60.0f);
}
} // namespace smp

//==============================================================================
// Wavetables sacadas de la biblioteca: análisis armónico síncrono con el tono (ventana Hann de 4 periodos),
// así cada frame es un ciclo limpio del sonido real en ese instante — el ataque, el cuerpo y la cola
// quedan repartidos por la posición de la tabla.
namespace smp
{
inline Spectrum harmonicsAt (const float* x, int len, double sr, double f0, double t)
{
    Spectrum sp ((size_t) Wavetable::size / 2 + 1, { 0.0f, 0.0f });
    const double P = sr / f0;
    const int W = juce::jmax (8, (int) (P * 4.0));
    const int c = juce::jlimit (W / 2, juce::jmax (W / 2, len - W / 2 - 1), (int) (t * sr));
    const int K = juce::jmin (Wavetable::maxHarm, (int) (0.45 * sr / f0));
    std::vector<double> win ((size_t) W);
    double wsum = 0.0;
    for (int n = 0; n < W; ++n) { win[(size_t) n] = 0.5 - 0.5 * std::cos (twoPi * (n + 0.5) / W); wsum += win[(size_t) n]; }
    for (int k = 1; k <= K; ++k)
    {
        const std::complex<double> rot = std::polar (1.0, -twoPi * k * f0 / sr);
        std::complex<double> z = std::polar (1.0, -twoPi * k * f0 * (c - W / 2) / sr), acc = 0.0;
        for (int n = 0; n < W; ++n)
        {
            const int i = c - W / 2 + n;
            if (i >= 0 && i < len) acc += z * (x[i] * win[(size_t) n]);
            z *= rot;
        }
        acc *= 2.0 / wsum;
        // como sinePartial: seno de amplitud |acc| y fase arg(acc)
        sp[(size_t) k] = sinePartial ((float) std::abs (acc), (float) (std::arg (acc) + juce::MathConstants<double>::halfPi));
    }
    return sp;
}

inline std::unique_ptr<Wavetable> tableFromSample (const char* name, const Vec& x, double f0, double t0, double t1, double curve = 1.0)
{
    return buildTable (juce::String::fromUTF8 (name), 32, [&x, f0, t0, t1, curve] (float t, Spectrum& s)
    {
        s = harmonicsAt (x.data(), (int) x.size(), SR, f0, t0 + (t1 - t0) * std::pow ((double) t, curve));
    });
}
} // namespace smp

// Banco de wavetables completo: las de fábrica + las hechas de samples (mismo orden que wavetableNames()).
struct FullWavetableBank : WavetableBank
{
    FullWavetableBank()
    {
        using namespace smp;
        auto ch0 = [] (int id) { return render (id).ch[0]; };
        auto vowelSweep = [] (int kind, double f0, const char* order, double bright)
        {
            VoiceSpec v; v.dur = 2.2; v.kind = kind; v.bright = bright; v.jitter = 0.0; v.vibCents = 0.0; v.seed = 3;
            v.f0 = [f0] (double) { return f0; };
            const int n = (int) std::strlen (order);
            for (int i = 0; i < n; ++i) v.vowels.push_back ({ 0.1 + 2.0 * i / (n - 1), order[i] });
            v.amp = [] (double t) { return juce::jmin (1.0, t / 0.02); };
            v.breath = [] (double) { return 0.0; };
            return voice (v);
        };
        const double c3 = midiHz (48), c4 = midiHz (60);
        { auto v = vowelSweep (1, c3, "aeiou", 0.0); tables.push_back (tableFromSample ("VOZ A-E-I-O-U", v, c3, 0.1, 2.1)); }
        { auto v = vowelSweep (2, midiHz (57), "aieoa", 4.0); tables.push_back (tableFromSample ("VOZ FEMENINA", v, midiHz (57), 0.1, 2.1)); }
        tables.push_back (tableFromSample ("CUATRO BORICUA", ch0 (S_CUATRO), c4, 0.04, 1.6, 1.6));
        tables.push_back (tableFromSample ("NYLON", ch0 (S_NYLON), c3, 0.05, 2.5, 1.6));
        tables.push_back (tableFromSample ("TRES", ch0 (S_TRES), c4, 0.04, 1.6, 1.6));
        tables.push_back (tableFromSample ("RHODES", ch0 (S_RHODES), c4, 0.003, 2.5, 2.0));
        tables.push_back (tableFromSample ("BRASS STAB", ch0 (S_METALES), c4, 0.02, 0.48, 1.0));
        tables.push_back (tableFromSample ("SAXO", ch0 (S_SAXO), midiHz (55), 0.06, 0.58, 1.0));
        // segunda tanda
        tables.push_back (tableFromSample ("PIANO DE COLA", ch0 (S_PIANO), c4, 0.03, 3.0, 1.6));
        tables.push_back (tableFromSample ("ARPA", ch0 (S_ARPA), c4, 0.05, 3.0, 1.6));
        tables.push_back (tableFromSample ("PIZZICATO", ch0 (S_PIZZ), c4, 0.04, 1.0, 1.4));
        tables.push_back (tableFromSample ("MARIMBA", ch0 (S_MARIMBA), c4, 0.004, 0.6, 1.8));
        tables.push_back (tableFromSample ("CAÑA", ch0 (S_FLAUTA), midiHz (72), 0.08, 2.6, 1.0));
        tables.push_back (tableFromSample ("CORO AAH", ch0 (S_CORO_AH), c4, 0.5, 3.6, 1.0));
        { auto v = vowelSweep (0, c3, "uoaei", 6.0); tables.push_back (tableFromSample ("VOZ GRAVE", v, c3, 0.1, 2.1)); }
        { auto v = vowelSweep (0, c3, "oaeie", 12.0); softClip (v, 2.5f); tables.push_back (tableFromSample ("GRITO", v, c3, 0.1, 2.1)); }
        // tercera tanda: mexa
        tables.push_back (tableFromSample ("REQUINTO", ch0 (S_REQUINTO), c4, 0.04, 1.5, 1.6));
        tables.push_back (tableFromSample ("TROMPETA", ch0 (S_TROMPETA), midiHz (67), 0.02, 0.2, 1.0));
        tables.push_back (tableFromSample ("TUBA", ch0 (S_TUBA), midiHz (36), 0.02, 0.7, 1.0));
    }
};

//==============================================================================
// Banco compartido entre instancias. Se renderiza en un hilo aparte al cargar el plugin.
struct SampleBank
{
    SampleBank()
    {
        worker = std::thread ([this]
        {
            for (int i = 0; i < numFactorySamples && ! quit.load(); ++i)
            {
                auto r = smp::render (i);
                auto sd = std::make_unique<SampleData>();
                const int len = (int) r.ch[0].size();
                sd->buf.setSize ((int) r.ch.size(), len);
                for (int c = 0; c < (int) r.ch.size(); ++c) sd->buf.copyFrom (c, 0, r.ch[(size_t) c].data(), len);
                sd->sr = smp::SR;
                sd->name = juce::String::fromUTF8 (sampleInfo()[i].name);
                sd->root = r.root;
                sd->loopStart = r.loopStart;
                sd->loopEnd = r.loopEnd;
                ptr[i].store (sd.get());
                owned[(size_t) i] = std::move (sd);
            }
            ready = true;
        });
    }
    ~SampleBank() { quit = true; if (worker.joinable()) worker.join(); }

    const SampleData* get (int i) const { return (i >= 0 && i < numFactorySamples) ? ptr[i].load() : nullptr; }
    void waitUntilReady() const { while (! ready.load()) std::this_thread::sleep_for (std::chrono::milliseconds (5)); }

private:
    std::atomic<const SampleData*> ptr[numFactorySamples] {};
    std::array<std::unique_ptr<SampleData>, numFactorySamples> owned;
    std::atomic<bool> ready { false }, quit { false };
    std::thread worker;
};
} // namespace rx
