#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <complex>
#include <functional>
#include <memory>
#include <vector>
#include <cmath>

namespace rx
{
// Wavetable con mipmaps limitados en banda (un nivel por octava).
struct Wavetable
{
    static constexpr int size = 2048, numMips = 11, stride = size + 1, maxHarm = 1023;

    juce::String name;
    int numFrames = 0;
    std::vector<float> data;   // [frame][mip][stride]

    const float* table (int frame, int mip) const
    {
        return data.data() + ((size_t) frame * numMips + (size_t) mip) * stride;
    }

    // inc = ciclos por muestra
    static int mipFor (double inc)
    {
        const double hmax = 0.45 / juce::jmax (1.0e-9, inc);
        int m = 0, h = 1024;
        while (h > hmax && m < numMips - 1) { h >>= 1; ++m; }
        return m;
    }
};

using Spectrum = std::vector<std::complex<float>>;   // índice = armónico (0..1024)

inline void fft (std::vector<std::complex<float>>& a, bool inverse)
{
    const int n = (int) a.size();
    for (int i = 1, j = 0; i < n; ++i)
    {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[(size_t) i], a[(size_t) j]);
    }
    // tabla de giros precalculada para el tamaño de wavetable (el caso común)
    static const std::vector<std::complex<float>> tw = []
    {
        std::vector<std::complex<float>> t ((size_t) Wavetable::size / 2);
        for (size_t k = 0; k < t.size(); ++k)
        {
            const double ang = juce::MathConstants<double>::twoPi * (double) k / Wavetable::size;
            t[k] = { (float) std::cos (ang), (float) std::sin (ang) };
        }
        return t;
    }();
    const bool fast = n == Wavetable::size;
    for (int len = 2; len <= n; len <<= 1)
    {
        const int half = len / 2;
        const int step = fast ? Wavetable::size / len : 0;
        const double ang = juce::MathConstants<double>::twoPi / len * (inverse ? 1.0 : -1.0);
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (int i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0, 0.0);
            for (int j = 0; j < half; ++j)
            {
                std::complex<float> wf;
                if (fast) { wf = tw[(size_t) (j * step)]; if (! inverse) wf = std::conj (wf); }
                else      { wf = { (float) w.real(), (float) w.imag() }; w *= wl; }
                const auto u = a[(size_t) (i + j)];
                const auto v = a[(size_t) (i + j + half)] * wf;
                a[(size_t) (i + j)] = u + v;
                a[(size_t) (i + j + half)] = u - v;
            }
        }
    }
}

inline Spectrum spectrumFromWave (const float* x)
{
    std::vector<std::complex<float>> a ((size_t) Wavetable::size);
    for (int n = 0; n < Wavetable::size; ++n) a[(size_t) n] = { x[n], 0.0f };
    fft (a, false);
    Spectrum s (1025);
    for (int k = 1; k <= Wavetable::maxHarm; ++k)
        s[(size_t) k] = a[(size_t) k] * (2.0f / Wavetable::size);
    return s;
}

// a = amplitud, fase seno
inline std::complex<float> sinePartial (float a, float phase = 0.0f)
{
    return { a * std::sin (phase), -a * std::cos (phase) };
}

// gen recibe el índice de frame
inline std::unique_ptr<Wavetable> buildTableFrames (const juce::String& name, int frames,
                                                    const std::function<void (int, Spectrum&)>& gen)
{
    auto wt = std::make_unique<Wavetable>();
    wt->name = name;
    wt->numFrames = frames;
    wt->data.assign ((size_t) frames * Wavetable::numMips * Wavetable::stride, 0.0f);

    std::vector<std::complex<float>> buf ((size_t) Wavetable::size);
    Spectrum s (1025);

    for (int f = 0; f < frames; ++f)
    {
        std::fill (s.begin(), s.end(), std::complex<float>());
        gen (f, s);
        s.resize (1025);
        s[0] = {};

        float scale = 1.0f;
        for (int m = 0; m < Wavetable::numMips; ++m)
        {
            const int H = juce::jmin (Wavetable::maxHarm, 1024 >> m);
            std::fill (buf.begin(), buf.end(), std::complex<float>());
            for (int k = 1; k <= H; ++k) buf[(size_t) k] = s[(size_t) k];
            fft (buf, true);

            auto* dst = const_cast<float*> (wt->table (f, m));
            if (m == 0)
            {
                float peak = 0.0f;
                for (int n = 0; n < Wavetable::size; ++n) peak = juce::jmax (peak, std::abs (buf[(size_t) n].real()));
                scale = peak > 1.0e-6f ? 1.0f / peak : 0.0f;
            }
            for (int n = 0; n < Wavetable::size; ++n) dst[n] = buf[(size_t) n].real() * scale;
            dst[Wavetable::size] = dst[0];
        }
    }
    return wt;
}

inline std::unique_ptr<Wavetable> buildTable (const juce::String& name, int frames,
                                              const std::function<void (float, Spectrum&)>& gen)
{
    return buildTableFrames (name, frames, [&gen, frames] (int f, Spectrum& s)
    {
        gen (frames > 1 ? (float) f / (float) (frames - 1) : 0.0f, s);
    });
}

// onda (sin normalizar) desde un espectro de armónicos
inline void waveFromSpectrum (const Spectrum& s, float* out)
{
    std::vector<std::complex<float>> buf ((size_t) Wavetable::size);
    for (int k = 1; k <= Wavetable::maxHarm && k < (int) s.size(); ++k) buf[(size_t) k] = s[(size_t) k];
    fft (buf, true);
    for (int n = 0; n < Wavetable::size; ++n) out[n] = buf[(size_t) n].real();
}

inline std::function<void (float, Spectrum&)> fromWave (std::function<float (float t, float p)> fn)
{
    return [fn] (float t, Spectrum& s)
    {
        std::vector<float> w ((size_t) Wavetable::size);
        for (int n = 0; n < Wavetable::size; ++n) w[(size_t) n] = fn (t, (float) n / (float) Wavetable::size);
        s = spectrumFromWave (w.data());
    };
}

// ---- Wavetables de fábrica (todas generadas aquí, sin muestras externas) ----
struct WavetableBank
{
    std::vector<std::unique_ptr<Wavetable>> tables;

    WavetableBank()
    {
        constexpr float pi = juce::MathConstants<float>::pi, twoPi = juce::MathConstants<float>::twoPi;
        static constexpr int F = 32;   // static: MSVC no captura constexpr locales sin [ ]
        auto add = [this] (const char* n, std::function<void (float, Spectrum&)> g)
        {
            tables.push_back (buildTable (juce::String::fromUTF8 (n), F, g));
        };

        // 1 BÁSICO: seno → triángulo → sierra → cuadrada
        add ("BÁSICO", [pi] (float t, Spectrum& s)
        {
            auto shape = [pi] (int w, int k) -> float
            {
                switch (w)
                {
                    case 0:  return k == 1 ? 1.0f : 0.0f;
                    case 1:  return (k % 2 == 1) ? (8.0f / (pi * pi)) * ((((k - 1) / 2) % 2 == 0) ? 1.0f : -1.0f) / (float) (k * k) : 0.0f;
                    case 2:  return (2.0f / pi) * ((k % 2 == 1) ? 1.0f : -1.0f) / (float) k;
                    default: return (k % 2 == 1) ? 4.0f / (pi * (float) k) : 0.0f;
                }
            };
            const float seg = t * 3.0f;
            const int i = juce::jmin (2, (int) seg);
            const float fr = seg - (float) i;
            for (int k = 1; k <= Wavetable::maxHarm; ++k)
                s[(size_t) k] = sinePartial (shape (i, k) * (1.0f - fr) + shape (i + 1, k) * fr);
        });

        // 2 PULSO PWM
        add ("PULSO PWM", fromWave ([] (float t, float p)
        {
            const float w = 0.5f - 0.46f * t;
            return p < w ? 1.0f : -1.0f;
        }));

        // 3 VOCAL CHOP: formantes A-E-I-O-U
        add ("VOCAL CHOP", [] (float t, Spectrum& s)
        {
            static const float fm[5][3] = { { 800, 1150, 2900 }, { 400, 1700, 2600 }, { 280, 2250, 2950 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
            static const float gm[3] = { 1.0f, 0.6f, 0.3f }, bw[3] = { 110.0f, 140.0f, 210.0f };
            static std::vector<float> phases = []
            {
                std::vector<float> p (1025); juce::Random r (77);
                for (auto& v : p) v = r.nextFloat() * juce::MathConstants<float>::twoPi;
                return p;
            }();
            const float seg = t * 4.0f;
            const int i = juce::jmin (3, (int) seg);
            const float fr = seg - (float) i;
            const float f0 = 100.0f;
            for (int k = 1; k <= 200; ++k)
            {
                float a = 0.0f;
                for (int j = 0; j < 3; ++j)
                {
                    const float F0 = fm[i][j] * (1.0f - fr) + fm[i + 1][j] * fr;
                    const float d = ((float) k * f0 - F0) / bw[j];
                    a += gm[j] * std::exp (-0.5f * d * d);
                }
                a = a * std::pow ((float) k, -0.35f) + 0.004f / (float) k;
                s[(size_t) k] = sinePartial (a, phases[(size_t) k]);
            }
        });

        // 4 MARIMBA BELL
        add ("MARIMBA BELL", [] (float t, Spectrum& s)
        {
            auto put = [&s] (int k, float a) { s[(size_t) k] += sinePartial (a); };
            put (1, 1.0f); put (4, 0.6f); put (10, 0.32f);
            put (2, 0.15f * t); put (3, 0.4f * t); put (7, 0.3f * t); put (13, 0.2f * t); put (16, 0.12f * t); put (20, 0.1f * t * t);
            for (int k = 21; k <= 60; ++k) put (k, 0.02f * t * t * std::exp (-(float) (k - 21) / 15.0f));
        });

        // 5 PLUCK GLASS: espectro con peine
        add ("PLUCK GLASS", [twoPi] (float t, Spectrum& s)
        {
            for (int k = 1; k <= 400; ++k)
            {
                const float comb = 0.5f + 0.5f * std::cos (twoPi * (float) k * (0.04f + 0.25f * t));
                const float a = std::pow ((float) k, -1.1f) * comb * comb * std::exp (-(float) k / (18.0f + 70.0f * t));
                s[(size_t) k] = sinePartial (a);
            }
        });

        // 6 SUB 808: seno saturado
        add ("SUB 808", fromWave ([twoPi] (float t, float p) { return std::tanh (std::sin (twoPi * p) * (1.0f + 6.0f * t)); }));

        // 7 FM ORGÁNICO
        add ("FM ORGÁNICO", fromWave ([twoPi] (float t, float p)
        {
            return std::sin (twoPi * p + 3.5f * t * std::sin (twoPi * 2.0f * p));
        }));

        // 8 FM METAL
        add ("FM METAL", fromWave ([twoPi] (float t, float p)
        {
            return std::sin (twoPi * p + 5.0f * t * std::sin (twoPi * 3.0f * p) + 2.0f * t * std::sin (twoPi * 7.0f * p));
        }));

        // 9 HARD SYNC
        add ("HARD SYNC", fromWave ([] (float t, float p)
        {
            const float r = 1.0f + 7.0f * t;
            const float x = p * r;
            return 2.0f * (x - std::floor (x)) - 1.0f;
        }));

        // 10 WAVEFOLD
        add ("WAVEFOLD", fromWave ([twoPi, pi] (float t, float p)
        {
            return std::sin (0.5f * pi * (1.0f + 7.0f * t) * std::sin (twoPi * p));
        }));

        // 11 DIGITAL: sierra reducida en bits y en resolución
        add ("DIGITAL", fromWave ([] (float t, float p)
        {
            const float steps = (float) (256 >> juce::jlimit (0, 5, (int) (t * 5.0f)));
            const float pq = std::floor (p * steps) / steps;
            const float levels = juce::jmax (2.0f, 64.0f * std::pow (2.0f, -5.0f * t));
            return std::round ((2.0f * pq - 1.0f) * levels) / levels;
        }));

        // 12 FLAUTA
        add ("FLAUTA", [] (float t, Spectrum& s)
        {
            for (int k = 1; k <= 40; ++k)
            {
                const float a = std::exp (-(float) (k - 1) / (1.5f + 5.0f * t)) * ((k % 2 == 1) ? 1.0f : 0.35f + 0.4f * t);
                s[(size_t) k] = sinePartial (a);
            }
        });

        // ---- tablas añadidas para el banco de sonidos clásicos (van después de PERSONALIZADO) ----
        auto bump = [] (float k, float centre, float width) { const float d = (k - centre) / width; return std::exp (-0.5f * d * d); };
        static const std::vector<float> rph = []
        {
            std::vector<float> p (1025); juce::Random r (2004);
            for (auto& v : p) v = r.nextFloat() * juce::MathConstants<float>::twoPi;
            return p;
        }();

        // CUERDAS: sierra con cuerpo resonante; posición = brillo del arco
        add ("CUERDAS", [bump] (float t, Spectrum& s)
        {
            for (int k = 1; k <= 300; ++k)
            {
                const float kf = (float) k;
                const float a = (1.0f / kf) * std::exp (-kf / (3.0f + 55.0f * t)) * (1.0f + 0.7f * bump (kf, 5.0f, 2.0f) + 0.4f * bump (kf, 13.0f, 4.0f));
                s[(size_t) k] = sinePartial (a, rph[(size_t) k] * 0.35f);
            }
        });

        // PIANO: martillo en 1/7 de la cuerda; posición = fuerza (brillo)
        add ("PIANO", [pi] (float t, Spectrum& s)
        {
            for (int k = 1; k <= 200; ++k)
            {
                const float kf = (float) k;
                const float a = std::pow (kf, -1.25f) * std::exp (-kf / (2.5f + 30.0f * t)) * (0.15f + std::abs (std::sin (pi * kf / 7.0f)));
                s[(size_t) k] = sinePartial (a);
            }
        });

        // STEEL DRUM: fundamental, octava y doceava fuertes; posición = brillo metálico
        add ("STEEL DRUM", [] (float t, Spectrum& s)
        {
            auto put = [&s] (int k, float a) { s[(size_t) k] += sinePartial (a); };
            put (1, 1.0f); put (2, 0.85f); put (3, 0.45f + 0.2f * t); put (4, 0.2f + 0.3f * t);
            put (5, 0.12f * t); put (6, 0.18f * t); put (8, 0.14f * t); put (9, 0.06f * t); put (12, 0.08f * t * t);
        });

        // KALIMBA: púa con sobretono cerca de 6x; posición = ataque metálico
        add ("KALIMBA", [] (float t, Spectrum& s)
        {
            auto put = [&s] (int k, float a) { s[(size_t) k] += sinePartial (a); };
            put (1, 1.0f); put (2, 0.12f); put (6, 0.15f + 0.35f * t); put (7, 0.05f * t); put (12, 0.1f * t * t); put (17, 0.05f * t * t);
        });

        // METALES: sierra con formante de bronce; posición = apertura (brillo)
        add ("METALES", [bump] (float t, Spectrum& s)
        {
            for (int k = 1; k <= 300; ++k)
            {
                const float kf = (float) k;
                const float a = std::pow (kf, -0.8f) * std::exp (-kf / (2.0f + 40.0f * t)) * (1.0f + 0.9f * bump (kf, 4.0f + 6.0f * t, 3.0f));
                s[(size_t) k] = sinePartial (a);
            }
        });

        // CORO: "AAH" → "OOH" con formantes anchos
        add ("CORO", [] (float t, Spectrum& s)
        {
            static const float fm[3][3] = { { 750, 1150, 2800 }, { 550, 950, 2700 }, { 400, 800, 2600 } };
            const float seg = t * 2.0f;
            const int i = juce::jmin (1, (int) seg);
            const float fr = seg - (float) i;
            const float f0 = 130.0f, gm[3] = { 1.0f, 0.5f, 0.22f }, bw[3] = { 160.0f, 200.0f, 320.0f };
            for (int k = 1; k <= 160; ++k)
            {
                float a = 0.0f;
                for (int j = 0; j < 3; ++j)
                {
                    const float F0 = fm[i][j] * (1.0f - fr) + fm[i + 1][j] * fr;
                    const float d = ((float) k * f0 - F0) / bw[j];
                    a += gm[j] * std::exp (-0.5f * d * d);
                }
                a = a * std::pow ((float) k, -0.3f) + 0.002f / (float) k;
                s[(size_t) k] = sinePartial (a, rph[(size_t) k]);
            }
        });

        // ÓRGANO: registros de drawbars (8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1')
        add ("ÓRGANO", [] (float t, Spectrum& s)
        {
            static const int harm[7] = { 1, 2, 3, 4, 5, 6, 8 };
            static const float reg[4][7] = { { 1, 0.6f, 0, 0, 0, 0, 0 }, { 1, 1, 1, 0, 0, 0, 0 },
                                             { 1, 0.8f, 0.8f, 0.6f, 0, 0.5f, 0.4f }, { 1, 1, 1, 1, 0.7f, 1, 1 } };
            const float seg = t * 3.0f;
            const int i = juce::jmin (2, (int) seg);
            const float fr = seg - (float) i;
            for (int j = 0; j < 7; ++j)
                s[(size_t) harm[j]] += sinePartial (reg[i][j] * (1.0f - fr) + reg[i + 1][j] * fr);
        });

        // ACORDEÓN: lengüeta (pulso estrecho) con formante; posición = ancho del pulso
        add ("ACORDEÓN", [pi, bump] (float t, Spectrum& s)
        {
            const float w = 0.38f - 0.26f * t;
            for (int k = 1; k <= 200; ++k)
            {
                const float kf = (float) k;
                const float a = std::abs (std::sin (pi * kf * w)) / kf * (1.0f + 0.8f * bump (kf, 9.0f, 3.0f)) * std::exp (-kf / 60.0f);
                s[(size_t) k] = sinePartial (a);
            }
        });

        // GUITARRA: cuerda pulsada; posición = punto de pulsación (del puente al centro)
        add ("GUITARRA", [pi] (float t, Spectrum& s)
        {
            const float p = 0.08f + 0.32f * t;
            for (int k = 1; k <= 200; ++k)
            {
                const float kf = (float) k;
                const float a = std::abs (std::sin (pi * kf * p)) / (kf * kf * p) * std::exp (-kf / 45.0f);
                s[(size_t) k] = sinePartial (a);
            }
        });

        // CAJA DE MÚSICA: dientes metálicos agudos
        add ("CAJA DE MÚSICA", [] (float t, Spectrum& s)
        {
            auto put = [&s] (int k, float a) { s[(size_t) k] += sinePartial (a); };
            put (1, 1.0f); put (3, 0.1f * t); put (5, 0.45f); put (11, 0.25f + 0.1f * t); put (17, 0.12f * t); put (24, 0.08f * t * t);
        });

        // SIERRA ANALÓGICA: cálida → brillante, con fases ligeramente desplazadas
        add ("SIERRA ANALÓGICA", [] (float t, Spectrum& s)
        {
            const float fc = 12.0f + 300.0f * t * t;
            for (int k = 1; k <= Wavetable::maxHarm; ++k)
            {
                const float kf = (float) k;
                const float a = (1.0f / kf) / (1.0f + (kf / fc) * (kf / fc)) * (k % 2 == 0 ? 0.92f : 1.0f);
                s[(size_t) k] = sinePartial (a, (rph[(size_t) k] - juce::MathConstants<float>::pi) * 0.08f);
            }
        });

        // CHIP 8 BIT: pulso 12.5% → 25% → 50% → triángulo de 4 bits
        add ("CHIP 8 BIT", fromWave ([] (float t, float p)
        {
            if (t < 0.75f)
            {
                const float w = t < 0.25f ? 0.125f : (t < 0.5f ? 0.25f : 0.5f);
                return p < w ? 1.0f : -1.0f;
            }
            const float tri = 1.0f - 4.0f * std::abs (p - 0.5f);
            return std::round (tri * 7.5f) / 7.5f;
        }));
    }
};

// Corta audio en frames de 2048 muestras (estilo "wavetable wav"), hasta 64 frames
inline std::vector<std::vector<float>> framesFromAudio (const juce::AudioBuffer<float>& in)
{
    std::vector<std::vector<float>> frames;
    const int len = in.getNumSamples();
    if (len < 16 || in.getNumChannels() < 1) return frames;

    std::vector<float> mono ((size_t) len);
    for (int i = 0; i < len; ++i)
    {
        float v = 0.0f;
        for (int c = 0; c < in.getNumChannels(); ++c) v += in.getSample (c, i);
        mono[(size_t) i] = v / (float) in.getNumChannels();
    }

    const int N = Wavetable::size;
    if (len < N)
    {
        std::vector<float> f ((size_t) N);
        for (int n = 0; n < N; ++n)
        {
            const float x = (float) n * (float) len / (float) N;
            const int i0 = (int) x;
            const float fr = x - (float) i0;
            f[(size_t) n] = mono[(size_t) i0] * (1.0f - fr) + mono[(size_t) ((i0 + 1) % len)] * fr;
        }
        frames.push_back (std::move (f));
    }
    else
    {
        const int available = len / N;
        const int count = juce::jmin (64, available);
        for (int i = 0; i < count; ++i)
        {
            const int idx = count > 1 ? juce::roundToInt ((double) i * (available - 1) / (count - 1)) : 0;
            frames.emplace_back (mono.begin() + idx * N, mono.begin() + (idx + 1) * N);
        }
    }

    return frames;
}

inline std::unique_ptr<Wavetable> wavetableFromAudio (const juce::AudioBuffer<float>& in, const juce::String& name)
{
    auto frames = framesFromAudio (in);
    if (frames.empty()) return nullptr;
    const int nf = (int) frames.size();
    return buildTable (name, nf, [&frames, nf] (float t, Spectrum& s)
    {
        const int f = juce::jlimit (0, nf - 1, juce::roundToInt (t * (float) (nf - 1)));
        s = spectrumFromWave (frames[(size_t) f].data());
    });
}
} // namespace rx
