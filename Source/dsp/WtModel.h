#pragma once
#include "Wavetable.h"

namespace rx
{
// Wavetable editable: keyframes (una onda de 2048 muestras cada uno) colocados en una
// línea de 64 posiciones. Los frames intermedios se interpolan al renderizar.
struct WtKey
{
    int pos = 0;
    std::vector<float> wave = std::vector<float> ((size_t) Wavetable::size, 0.0f);
};

struct WtModel
{
    static constexpr int numFrames = 64;
    enum Interp { crossfade = 0, spectral = 1 };

    juce::String name { "PERSONALIZADA" };
    int interp = crossfade;
    std::vector<WtKey> keys;   // ordenados por pos, sin repetidos

    bool empty() const { return keys.empty(); }

    void sort()
    {
        std::sort (keys.begin(), keys.end(), [] (const WtKey& a, const WtKey& b) { return a.pos < b.pos; });
    }

    int keyAt (int pos) const
    {
        for (int i = 0; i < (int) keys.size(); ++i)
            if (keys[(size_t) i].pos == pos) return i;
        return -1;
    }

    // Onda interpolada (en el tiempo) en una posición cualquiera; útil para vista previa
    std::vector<float> waveAt (int pos) const
    {
        std::vector<float> w ((size_t) Wavetable::size, 0.0f);
        if (keys.empty()) return w;
        if (pos <= keys.front().pos) return keys.front().wave;
        if (pos >= keys.back().pos) return keys.back().wave;
        for (size_t i = 0; i + 1 < keys.size(); ++i)
        {
            const auto& a = keys[i];
            const auto& b = keys[i + 1];
            if (pos >= a.pos && pos <= b.pos)
            {
                const float t = (float) (pos - a.pos) / (float) juce::jmax (1, b.pos - a.pos);
                for (size_t n = 0; n < w.size(); ++n) w[n] = a.wave[n] + (b.wave[n] - a.wave[n]) * t;
                break;
            }
        }
        return w;
    }

    std::unique_ptr<Wavetable> render() const
    {
        if (keys.empty()) return nullptr;
        std::vector<Spectrum> spec;
        std::vector<std::vector<float>> mag, ph;
        for (auto& k : keys) spec.push_back (spectrumFromWave (k.wave.data()));
        if (interp == spectral)
        {
            for (auto& s : spec)
            {
                std::vector<float> m (s.size()), p (s.size());
                for (size_t i = 0; i < s.size(); ++i) { m[i] = std::abs (s[i]); p[i] = std::arg (s[i]); }
                mag.push_back (std::move (m));
                ph.push_back (std::move (p));
            }
        }

        const int frames = keys.size() == 1 ? 1 : numFrames;
        return buildTableFrames (name, frames, [&] (int f, Spectrum& s)
        {
            if (frames == 1 || f <= keys.front().pos) { s = spec.front(); return; }
            if (f >= keys.back().pos) { s = spec.back(); return; }
            size_t i = 0;
            while (i + 2 < keys.size() && f > keys[i + 1].pos) ++i;
            const float t = (float) (f - keys[i].pos) / (float) juce::jmax (1, keys[i + 1].pos - keys[i].pos);
            s.assign (spec[i].size(), {});
            if (interp == spectral)
            {
                constexpr float pi = juce::MathConstants<float>::pi;
                for (size_t k = 1; k < s.size(); ++k)
                {
                    const float m = mag[i][k] + (mag[i + 1][k] - mag[i][k]) * t;
                    if (m < 1.0e-7f) continue;
                    float d = ph[i + 1][k] - ph[i][k];
                    while (d > pi) d -= 2.0f * pi;
                    while (d < -pi) d += 2.0f * pi;
                    s[k] = std::polar (m, ph[i][k] + d * t);
                }
            }
            else
            {
                for (size_t k = 1; k < s.size(); ++k) s[k] = spec[i][k] + (spec[i + 1][k] - spec[i][k]) * t;
            }
        });
    }

    // ---- Conversión desde tablas / audio ----
    static WtModel fromTable (const Wavetable& t)
    {
        WtModel m;
        m.name = t.name;
        const int nf = juce::jmax (1, t.numFrames);
        for (int f = 0; f < nf; ++f)
        {
            WtKey k;
            k.pos = nf > 1 ? juce::roundToInt ((double) f * (numFrames - 1) / (nf - 1)) : 0;
            const float* src = t.table (f, 0);
            std::copy (src, src + Wavetable::size, k.wave.begin());
            if (m.keyAt (k.pos) < 0) m.keys.push_back (std::move (k));
        }
        return m;
    }

    static WtModel fromFrames (const std::vector<std::vector<float>>& frames, const juce::String& name)
    {
        WtModel m;
        m.name = name;
        const int nf = (int) frames.size();
        for (int f = 0; f < nf; ++f)
        {
            WtKey k;
            k.pos = nf > 1 ? juce::roundToInt ((double) f * (numFrames - 1) / (nf - 1)) : 0;
            k.wave = frames[(size_t) f];
            k.wave.resize ((size_t) Wavetable::size, 0.0f);
            if (m.keyAt (k.pos) < 0) m.keys.push_back (std::move (k));
        }
        return m;
    }

    // ---- Serialización compacta (int16 por muestra con escala por keyframe) ----
    static constexpr int magic = 0x52585754;   // "RXWT"

    juce::String toBase64() const
    {
        if (keys.empty()) return {};
        juce::MemoryOutputStream out;
        out.writeInt (magic);
        out.writeInt (1);
        out.writeInt (interp);
        out.writeString (name);
        out.writeInt ((int) keys.size());
        for (auto& k : keys)
        {
            out.writeShort ((short) k.pos);
            float peak = 1.0e-9f;
            for (float v : k.wave) peak = juce::jmax (peak, std::abs (v));
            out.writeFloat (peak);
            for (float v : k.wave) out.writeShort ((short) juce::jlimit (-32767, 32767, juce::roundToInt (v / peak * 32767.0f)));
        }
        return out.getMemoryBlock().toBase64Encoding();
    }

    static WtModel fromBase64 (const juce::String& s)
    {
        WtModel m;
        juce::MemoryBlock mb;
        if (s.isEmpty() || ! mb.fromBase64Encoding (s)) return m;
        juce::MemoryInputStream in (mb, false);
        if (in.readInt() != magic || in.readInt() != 1) return m;
        m.interp = juce::jlimit (0, 1, in.readInt());
        m.name = in.readString();
        const int n = in.readInt();
        if (n < 0 || n > numFrames) return {};
        for (int i = 0; i < n; ++i)
        {
            WtKey k;
            k.pos = juce::jlimit (0, numFrames - 1, (int) in.readShort());
            const float peak = in.readFloat();
            for (auto& v : k.wave) v = (float) in.readShort() / 32767.0f * peak;
            if (in.isExhausted() && i < n - 1) return {};
            if (m.keyAt (k.pos) < 0) m.keys.push_back (std::move (k));
        }
        m.sort();
        return m;
    }
};
} // namespace rx
