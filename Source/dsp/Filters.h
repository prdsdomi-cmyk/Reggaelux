#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>

namespace rx
{
enum FilterType { ftLadder24 = 0, ftLadder12, ftSvfLp12, ftSvfLp24, ftSvfHp, ftSvfBp, ftSvfNotch, ftComb };

inline float cutoffToG (float fc, float sr)
{
    return std::tan (juce::MathConstants<float>::pi * juce::jlimit (16.0f, sr * 0.45f, fc) / sr);
}

// Un canal de filtro: contiene el estado de todos los tipos.
struct FilterChannel
{
    float s[4] {};
    float ic1 = 0, ic2 = 0, jc1 = 0, jc2 = 0;
    std::vector<float> comb;
    int w = 0;

    void prepare() { comb.assign (8192, 0.0f); w = 0; reset(); }

    void reset()
    {
        for (auto& v : s) v = 0;
        ic1 = ic2 = jc1 = jc2 = 0;
        std::fill (comb.begin(), comb.end(), 0.0f);
    }

    static inline float svf (float x, float g, float k, float& c1, float& c2, int mode)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - c2;
        const float v1 = a1 * c1 + a2 * v3;
        const float v2 = c2 + a2 * c1 + a3 * v3;
        c1 = 2.0f * v1 - c1;
        c2 = 2.0f * v2 - c2;
        switch (mode)
        {
            case 1:  return x - k * v1 - v2;   // HP
            case 2:  return v1;                // BP
            case 3:  return x - k * v1;        // notch
            default: return v2;                // LP
        }
    }

    // g = tan(pi fc / sr), res 0..1, delay = sr / fc (para comb), drive 0..1, mix 0..1
    inline float process (float x, int type, float g, float res, float delay, float drive, float mix)
    {
        const float dry = x;
        if (drive > 0.001f)
        {
            const float dg = 1.0f + drive * 12.0f;
            x = std::tanh (x * dg) / (1.0f + 0.25f * (dg - 1.0f));
        }

        float y;
        switch (type)
        {
            case ftLadder24:
            case ftLadder12:
            {
                const float k = res * 3.9f;
                const float G = g / (1.0f + g), b = 1.0f / (1.0f + g);
                const float sigma = G * G * G * b * s[0] + G * G * b * s[1] + G * b * s[2] + b * s[3];
                float u = (x * (1.0f + 0.6f * k) - k * sigma) / (1.0f + k * G * G * G * G);
                u = std::tanh (u);
                float in = u, y2 = 0;
                for (int i = 0; i < 4; ++i)
                {
                    const float v = (in - s[i]) * G;
                    const float o = v + s[i];
                    s[i] = o + v;
                    in = o;
                    if (i == 1) y2 = o;
                }
                y = type == ftLadder24 ? in : y2;
                break;
            }
            case ftSvfLp12:  y = svf (x, g, 2.0f - 1.96f * res, ic1, ic2, 0); break;
            case ftSvfLp24:  y = svf (svf (x, g, 1.414f, jc1, jc2, 0), g, 2.0f - 1.96f * res, ic1, ic2, 0); break;
            case ftSvfHp:    y = svf (x, g, 2.0f - 1.96f * res, ic1, ic2, 1); break;
            case ftSvfBp:    y = svf (x, g, 2.0f - 1.96f * res, ic1, ic2, 2) * (1.0f + res); break;
            case ftSvfNotch: y = svf (x, g, 2.0f - 1.9f * res + 0.1f, ic1, ic2, 3); break;
            case ftComb:
            default:
            {
                const int len = (int) comb.size();
                const float d = juce::jlimit (2.0f, (float) (len - 2), delay);
                float rp = (float) w - d;
                if (rp < 0) rp += (float) len;
                const int i0 = (int) rp;
                const float fr = rp - (float) i0;
                const float dl = comb[(size_t) i0] * (1.0f - fr) + comb[(size_t) ((i0 + 1) % len)] * fr;
                const float fb = res * 0.97f;
                y = x + fb * dl;
                comb[(size_t) w] = std::tanh (y);
                if (++w >= len) w = 0;
                y *= (1.0f - 0.5f * fb);
                break;
            }
        }
        return dry + (y - dry) * mix;
    }
};
} // namespace rx
