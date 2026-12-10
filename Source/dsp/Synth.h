#pragma once
#include "../Params.h"
#include "Wavetable.h"
#include "Filters.h"
#include <array>
#include <atomic>

namespace rx
{
struct SampleData
{
    juce::AudioBuffer<float> buf;
    double sr = 44100.0;
    juce::String name;
    float root = 60.0f;              // nota MIDI a la que suena tal cual
    int loopStart = 0, loopEnd = 0;  // loopEnd > loopStart: región de loop (ya con crossfade); si no, todo el archivo
};

// Todo lo que el motor necesita para un bloque de audio, leído de los parámetros.
struct Block
{
    double sr = 44100.0;
    float baseNorm[numDests] {};
    float baseReal[numDests] {};
    bool modded[numDests] {};
    const juce::NormalisableRange<float>* ranges = nullptr;

    struct Slot { int src = 0, dst = 0; float amt = 0; };
    Slot slots[numSlots];
    int numActive = 0;

    struct Osc  { bool on = false; int uni = 1; int route = 0; const Wavetable* table = nullptr; } osc[numOsc];
    struct Smp  { bool on = false; int type = 0; bool loop = true; int route = 0; const SampleData* data = nullptr;
                  float tune = 0.0f, start = 0.0f; bool key = true, oneShot = false; } smp;
    struct Filt { bool on = false; int type = 0; float kt = 0; } filt[numFilters];
    bool serial = false;
    struct EnvP { float a = 0.01f, d = 0.3f, s = 0.5f, r = 0.3f; } env[numEnv];
    struct LfoP { int shape = 0, sync = 0, mode = 0; float smooth = 0, delay = 0; } lfo[numLfo];

    int voices = 8;
    float glide = 0.0f;
    bool legato = false;
    int bendRange = 2;
    float velSens = 0.7f;
    float macros[numMacros] {};

    double bpm = 120.0, ppq = 0.0;
    bool playing = false, hasPpq = false;
};

//==============================================================================
struct Env
{
    enum Stage { Idle, Att, Dec, Sus, Rel };
    Stage st = Idle;
    float v = 0.0f, start = 0.0f, t = 0.0f;

    void noteOn()  { st = Att; start = v; t = 0.0f; }
    void noteOff() { if (st != Idle) { st = Rel; start = v; t = 0.0f; } }
    void kill()    { st = Idle; v = 0.0f; }

    inline float next (const Block::EnvP& p, float dt)
    {
        switch (st)
        {
            case Att:
                t += dt / p.a;
                if (t >= 1.0f) { v = 1.0f; st = Dec; t = 0.0f; }
                else v = start + (1.0f - start) * t;
                break;
            case Dec:
            {
                t += dt / p.d;
                if (t >= 1.0f) { v = p.s; st = Sus; }
                else { const float q = 1.0f - t; v = p.s + (1.0f - p.s) * q * q * q; }
                break;
            }
            case Sus: v += (p.s - v) * 0.05f; break;
            case Rel:
            {
                t += dt / p.r;
                if (t >= 1.0f) { v = 0.0f; st = Idle; }
                else { const float q = 1.0f - t; v = start * q * q * q; }
                break;
            }
            case Idle: default: v = 0.0f; break;
        }
        return v;
    }
};

inline float lfoShape (int shape, double ph, float held, float prevHeld)
{
    const float p = (float) ph;
    switch (shape)
    {
        case 0:  return std::sin (juce::MathConstants<float>::twoPi * p);
        case 1:  return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
        case 2:  return 2.0f * p - 1.0f;
        case 3:  return 1.0f - 2.0f * p;
        case 4:  return p < 0.5f ? 1.0f : -1.0f;
        case 5:  return held;
        default:
        {
            const float c = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * p);
            return prevHeld + (held - prevHeld) * c;
        }
    }
}

struct Lfo
{
    double phase = 0.0;
    float held = 0.0f, prevHeld = 0.0f, smooth = 0.0f, time = 0.0f;

    void advance (double inc, juce::Random& rng)
    {
        phase += inc;
        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            newRandom (rng);
        }
    }
    void newRandom (juce::Random& rng) { prevHeld = held; held = rng.nextFloat() * 2.0f - 1.0f; }
};

//==============================================================================
struct Voice
{
    static constexpr int sub = 32;

    bool active = false, held = false, sustained = false;
    bool oneShotHold = false, pendingRel = false;   // ONE-SHOT: la muestra suena entera aunque se suelte la tecla
    int note = -1;
    float vel = 0.0f, rand01 = 0.0f, pressure = 0.0f;
    juce::uint64 age = 0;
    float pitch = 60.0f, target = 60.0f, glideRate = 0.0f;

    Env env[numEnv];
    Lfo lfo[numLfo];
    float lfoRate[numLfo] { 2.0f, 2.0f, 2.0f };

    double ph[numOsc][maxUnison] {};
    float prevPos[numOsc] { -1.0f, -1.0f, -1.0f };
    double smpPos = 0.0;
    bool smpDone = false;
    float pink[7] {};
    float nzLp[2] {}, nzHp[2] {};   // color del ruido según la nota

    FilterChannel fch[numFilters][2];
    float prevG[numFilters] { -1.0f, -1.0f };
    float prevD[numFilters] { 100.0f, 100.0f };

    float src[numSrc] {};
    float modNorm[numVoiceDests] {};
    juce::Random rng;

    void prepare()
    {
        for (auto& f : fch) for (auto& c : f) c.prepare();
        active = false;
    }

    void start (int n, float velocity, float fromPitch, bool doGlide, float glideTime, bool retrigger, const Block& b)
    {
        note = n;
        target = (float) n;
        if (! active)
        {
            for (auto& f : fch) for (auto& c : f) c.reset();
            for (auto& g : prevG) g = -1.0f;
            for (auto& p : prevPos) p = -1.0f;
            for (int o = 0; o < numOsc; ++o)
                for (int u = 0; u < maxUnison; ++u)
                    ph[o][u] = b.osc[o].uni > 1 ? rng.nextDouble() : 0.0;
            for (auto& e : env) e.kill();
            for (auto& l : lfo) l.smooth = 0.0f;
            pressure = 0.0f;
        }
        pitch = (doGlide && fromPitch >= 0.0f) ? fromPitch : (float) n;
        glideRate = (doGlide && glideTime > 0.0005f) ? std::abs (target - pitch) / glideTime : 0.0f;

        if (retrigger || ! active)
        {
            vel = velocity;
            rand01 = rng.nextFloat();
            for (auto& e : env) e.noteOn();
            for (int l = 0; l < numLfo; ++l)
            {
                if (b.lfo[l].mode == 0) { lfo[l].phase = 0.0; lfo[l].newRandom (rng); lfo[l].newRandom (rng); }
                lfo[l].time = 0.0f;
            }
            smpPos = -1.0;   // el inicio real se fija en render (depende de la muestra)
            smpDone = false;
        }
        active = true;
        held = true;
        sustained = false;
        pendingRel = false;
    }

    void release (bool force = false)
    {
        held = false;
        if (! force && oneShotHold && ! smpDone) { pendingRel = true; return; }
        pendingRel = false;
        for (auto& e : env) e.noteOff();
    }

    void render (int n, float* outL, float* outR, const Block& b, const float* gLfo,
                 float modWheel, float chanPress, float bendSemis)
    {
        const float sr = (float) b.sr;
        const float dt = (float) n / sr;

        // ---- fuentes ----
        src[sNone] = 0.0f;
        src[sEnv1] = env[0].v;
        for (int e = 1; e < numEnv; ++e) src[sEnv1 + e] = env[e].next (b.env[e], dt);
        for (int l = 0; l < numLfo; ++l)
        {
            const auto& lp = b.lfo[l];
            auto& L = lfo[l];
            float raw;
            if (lp.mode == 1)
                raw = gLfo[l];
            else
            {
                raw = lfoShape (lp.shape, L.phase, L.held, L.prevHeld);
                const double rate = lp.sync > 0 ? b.bpm / 60.0 / lfoSyncBeats (lp.sync) : (double) lfoRate[l];
                L.advance (rate * dt, rng);
            }
            L.time += dt;
            const float fade = lp.delay > 0.001f ? juce::jmin (1.0f, L.time / lp.delay) : 1.0f;
            const float tau = lp.smooth * lp.smooth * 0.5f;
            const float coef = tau > 0.0005f ? 1.0f - std::exp (-dt / tau) : 1.0f;
            L.smooth += (raw * fade - L.smooth) * coef;
            src[sLfo1 + l] = L.smooth;
        }
        src[sVel]   = vel;
        src[sNote]  = juce::jlimit (-1.0f, 1.0f, ((float) note - 60.0f) / 48.0f);
        src[sRand]  = rand01;
        src[sPress] = juce::jmax (pressure, chanPress);
        src[sModW]  = modWheel;
        for (int m = 0; m < numMacros; ++m) src[sMacro1 + m] = b.macros[m];

        // ---- destinos modulados ----
        float val[numVoiceDests];
        for (int d = 0; d < numVoiceDests; ++d) { modNorm[d] = b.baseNorm[d]; val[d] = b.baseReal[d]; }
        for (int s = 0; s < b.numActive; ++s)
            if (b.slots[s].dst < numVoiceDests)
                modNorm[b.slots[s].dst] += b.slots[s].amt * src[b.slots[s].src];
        for (int d = 0; d < numVoiceDests; ++d)
            if (b.modded[d])
            {
                modNorm[d] = juce::jlimit (0.0f, 1.0f, modNorm[d]);
                val[d] = b.ranges[d].convertFrom0to1 (modNorm[d]);
            }
        for (int l = 0; l < numLfo; ++l) lfoRate[l] = val[lfoRateDest (l)];

        // ---- glide ----
        if (pitch != target)
        {
            const float step = glideRate * dt;
            if (glideRate <= 0.0f || std::abs (target - pitch) <= step) pitch = target;
            else pitch += (target > pitch ? step : -step);
        }

        float route[3][2][sub];   // F1, F2, directo
        std::memset (route, 0, sizeof (route));
        float tmp[2][sub];

        auto sendTo = [&] (int r)
        {
            auto add = [&] (int dst) { for (int i = 0; i < n; ++i) { route[dst][0][i] += tmp[0][i]; route[dst][1][i] += tmp[1][i]; } };
            switch (r)
            {
                case 0: add (0); break;
                case 1: add (1); break;
                case 2: add (0); add (1); break;
                default: add (2); break;
            }
        };

        // ---- osciladores ----
        for (int o = 0; o < numOsc; ++o)
        {
            const auto& op = b.osc[o];
            if (! op.on || op.table == nullptr) continue;
            const Wavetable& wt = *op.table;
            const int nf = wt.numFrames;
            const int base = oscDest (o, 0);

            const float semis = pitch + val[base + kSemi] + val[base + kFine] * 0.01f + bendSemis;
            const double f = 440.0 * std::exp2 ((semis - 69.0) / 12.0);
            const int uni = juce::jlimit (1, maxUnison, op.uni);
            const float cents = val[base + kDet] * val[base + kDet] * 100.0f;
            const int mip = Wavetable::mipFor (f * std::exp2 (cents / 1200.0) / sr);

            const float posT = val[base + kPos] * (float) (nf - 1);
            float pos0 = prevPos[o] < 0.0f ? posT : juce::jmin (prevPos[o], (float) (nf - 1));
            prevPos[o] = posT;
            const float dpos = (posT - pos0) / (float) n;

            const float lvl = val[base + kLvl] / std::sqrt ((float) uni);
            const float pan = val[base + kPan], spr = val[base + kSpr];

            std::memset (tmp, 0, sizeof (tmp));
            for (int u = 0; u < uni; ++u)
            {
                const float off = uni == 1 ? 0.0f : -1.0f + 2.0f * (float) u / (float) (uni - 1);
                const double inc = f * std::exp2 (cents * off / 1200.0) / sr;
                const float p = juce::jlimit (-1.0f, 1.0f, pan + spr * off);
                const float ang = (p + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
                const float gL = std::cos (ang) * 1.4142f * lvl, gR = std::sin (ang) * 1.4142f * lvl;

                double phs = ph[o][u];
                for (int i = 0; i < n; ++i)
                {
                    const float fpos = pos0 + dpos * (float) i;
                    const int fa = juce::jlimit (0, nf - 1, (int) fpos);
                    const int fb = juce::jmin (fa + 1, nf - 1);
                    const float pf = fpos - (float) fa;
                    const float* ta = wt.table (fa, mip);
                    const float* tb = wt.table (fb, mip);
                    const double x = phs * Wavetable::size;
                    const int i0 = (int) x;
                    const float fr = (float) (x - i0);
                    const float sa = ta[i0] + (ta[i0 + 1] - ta[i0]) * fr;
                    const float sb = tb[i0] + (tb[i0 + 1] - tb[i0]) * fr;
                    const float s = sa + (sb - sa) * pf;
                    tmp[0][i] += s * gL;
                    tmp[1][i] += s * gR;
                    phs += inc;
                    if (phs >= 1.0) phs -= 1.0;
                }
                ph[o][u] = phs;
            }
            sendTo (op.route);
        }

        // ---- sampler ----
        oneShotHold = b.smp.on && b.smp.oneShot && ! b.smp.loop && b.smp.type >= 2 && b.smp.data != nullptr;
        if (b.smp.on)
        {
            const float lvl = val[dSmpLvl];
            const float ang = (val[dSmpPan] + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            const float gL = std::cos (ang) * 1.4142f * lvl, gR = std::sin (ang) * 1.4142f * lvl;
            std::memset (tmp, 0, sizeof (tmp));
            if (b.smp.type == 0)
            {
                for (int i = 0; i < n; ++i) { const float w = rng.nextFloat() * 2.0f - 1.0f; tmp[0][i] = w * gL * 0.5f; tmp[1][i] = w * gR * 0.5f; }
            }
            else if (b.smp.type == 1)
            {
                for (int i = 0; i < n; ++i)
                {
                    const float w = rng.nextFloat() * 2.0f - 1.0f;
                    pink[0] = 0.99886f * pink[0] + w * 0.0555179f;
                    pink[1] = 0.99332f * pink[1] + w * 0.0750759f;
                    pink[2] = 0.96900f * pink[2] + w * 0.1538520f;
                    pink[3] = 0.86650f * pink[3] + w * 0.3104856f;
                    pink[4] = 0.55000f * pink[4] + w * 0.5329522f;
                    pink[5] = -0.7616f * pink[5] - w * 0.0168980f;
                    const float pv = (pink[0] + pink[1] + pink[2] + pink[3] + pink[4] + pink[5] + pink[6] + w * 0.5362f) * 0.11f;
                    pink[6] = w * 0.115926f;
                    tmp[0][i] = pv * gL; tmp[1][i] = pv * gR;
                }
            }
            if (b.smp.type <= 1 && b.smp.key)
            {
                // el ruido no tiene tono: lo "afinamos" moviendo su banda con la nota (Do4 = casi intacto)
                const float k = std::exp2 ((pitch - 60.0f + b.smp.tune + bendSemis) / 12.0f);
                const float fl = juce::jmin ((float) sr * 0.45f, 14000.0f * k), fh = juce::jmin (fl * 0.5f, 150.0f * k);
                const float al = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fl / (float) sr);
                const float ah = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fh / (float) sr);
                const float comp = 1.0f + 0.6f * juce::jlimit (0.0f, 1.0f, 1.0f - k);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < n; ++i)
                    {
                        nzLp[c] += al * (tmp[c][i] - nzLp[c]);
                        nzHp[c] += ah * (nzLp[c] - nzHp[c]);
                        tmp[c][i] = (nzLp[c] - nzHp[c]) * comp;
                    }
            }
            else if (b.smp.data != nullptr && ! smpDone)
            {
                const auto& sd = *b.smp.data;
                const int len = sd.buf.getNumSamples();
                const int chs = sd.buf.getNumChannels();
                if (len > 1)
                {
                    const bool hasLoop = sd.loopEnd > sd.loopStart + 16 && sd.loopEnd < len;
                    const double ls = hasLoop ? (double) sd.loopStart : 0.0;
                    const double le = hasLoop ? (double) sd.loopEnd : (double) (len - 1);
                    if (smpPos < 0.0) smpPos = (double) b.smp.start * (double) (len - 1);
                    const float semis = (b.smp.key ? pitch - sd.root : 0.0f) + b.smp.tune + bendSemis;
                    const double rate = sd.sr / sr * std::exp2 (semis / 12.0);
                    const float* c0 = sd.buf.getReadPointer (0);
                    const float* c1 = sd.buf.getReadPointer (chs > 1 ? 1 : 0);
                    for (int i = 0; i < n && ! smpDone; ++i)
                    {
                        const int i0 = (int) smpPos;
                        const int i1 = juce::jmin (i0 + 1, len - 1);
                        const float fr = (float) (smpPos - i0);
                        tmp[0][i] = (c0[i0] + (c0[i1] - c0[i0]) * fr) * gL;
                        tmp[1][i] = (c1[i0] + (c1[i1] - c1[i0]) * fr) * gR;
                        smpPos += rate;
                        if (smpPos >= le)
                        {
                            if (b.smp.loop && le - ls > 1.0) smpPos = ls + std::fmod (smpPos - ls, le - ls);
                            else if (smpPos >= len - 1) smpDone = true;
                        }
                    }
                }
            }
            sendTo (b.smp.route);
        }
        if (pendingRel && (smpDone || ! oneShotHold)) release (true);

        // ---- filtros ----
        float y[2][2][sub];
        for (int f = 0; f < numFilters; ++f)
        {
            float in[2][sub];
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                    in[c][i] = route[f][c][i] + ((f == 1 && b.serial) ? y[0][c][i] : 0.0f);

            const auto& fp = b.filt[f];
            if (! fp.on)
            {
                std::memcpy (y[f], in, sizeof (in));
                continue;
            }
            const int base = filtDest (f, 0);
            const float fc = juce::jlimit (16.0f, sr * 0.45f, val[base + kCut] * std::exp2 (fp.kt * (pitch - 60.0f) / 12.0f));
            const float gEnd = cutoffToG (fc, sr), dEnd = sr / fc;
            const float g0 = prevG[f] < 0.0f ? gEnd : prevG[f];
            const float d0 = prevG[f] < 0.0f ? dEnd : prevD[f];
            prevG[f] = gEnd; prevD[f] = dEnd;
            const float dg = (gEnd - g0) / (float) n, dd = (dEnd - d0) / (float) n;
            const float res = val[base + kRes], drv = val[base + kDrv], mix = val[base + kMix];
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                    y[f][c][i] = fch[f][c].process (in[c][i], fp.type, g0 + dg * (float) i, res, d0 + dd * (float) i, drv, mix);
        }

        // ---- amplitud ----
        const float velGain = 1.0f - b.velSens * (1.0f - vel);
        const float idt = 1.0f / sr;
        for (int i = 0; i < n; ++i)
        {
            const float e = env[0].next (b.env[0], idt) * velGain * 0.5f;
            const float l = (b.serial ? y[1][0][i] : y[0][0][i] + y[1][0][i]) + route[2][0][i];
            const float r = (b.serial ? y[1][1][i] : y[0][1][i] + y[1][1][i]) + route[2][1][i];
            outL[i] += l * e;
            outR[i] += r * e;
        }
        if (env[0].st == Env::Idle) { active = false; held = false; sustained = false; }
    }
};

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& v : voices) v.prepare();
        stack.clear();
        stack.reserve (128);
        lastVoice = -1;
        lastPitch = -1.0f;
    }

    void handle (const juce::MidiMessage& m, const Block& b)
    {
        if (m.isNoteOn())                   noteOn (m.getNoteNumber(), m.getFloatVelocity(), b);
        else if (m.isNoteOff())             noteOff (m.getNoteNumber(), b);
        else if (m.isPitchWheel())          bendNorm = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isControllerOfType (1))  modWheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isChannelPressure())     chanPressure = (float) m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch())
        {
            for (auto& v : voices)
                if (v.active && v.note == m.getNoteNumber()) v.pressure = (float) m.getAfterTouchValue() / 127.0f;
        }
        else if (m.isSustainPedalOn())      sustain = true;
        else if (m.isSustainPedalOff())
        {
            sustain = false;
            for (auto& v : voices)
                if (v.active && v.sustained) v.release();
        }
        else if (m.isAllSoundOff())         allOff();
        else if (m.isAllNotesOff())         { for (auto& v : voices) if (v.active) v.release (true); stack.clear(); }
    }

    void render (float* L, float* R, int num, const Block& b, int offset)
    {
        const float bendSemis = bendNorm * (float) b.bendRange;
        int pos = 0;
        while (pos < num)
        {
            const int n = juce::jmin (Voice::sub, num - pos);
            updateGlobalLfos (n, b, offset + pos);
            for (auto& v : voices)
                if (v.active) v.render (n, L + pos, R + pos, b, gLfoVal, modWheel, chanPressure, bendSemis);
            pos += n;
        }
    }

    void allOff()
    {
        for (auto& v : voices) { v.active = false; v.held = false; for (auto& e : v.env) e.kill(); }
        stack.clear();
    }

    const Voice* lastActiveVoice() const
    {
        return (lastVoice >= 0 && voices[(size_t) lastVoice].active) ? &voices[(size_t) lastVoice] : nullptr;
    }

    int activeCount() const { int c = 0; for (auto& v : voices) c += v.active ? 1 : 0; return c; }

    float modWheel = 0.0f, chanPressure = 0.0f, bendNorm = 0.0f;

private:
    void updateGlobalLfos (int n, const Block& b, int offset)
    {
        for (int l = 0; l < numLfo; ++l)
        {
            const auto& lp = b.lfo[l];
            auto& g = glfo[l];
            if (lp.sync > 0)
            {
                const double beats = lfoSyncBeats (lp.sync);
                if (b.playing && b.hasPpq)
                {
                    const double q = b.ppq + (double) offset * b.bpm / 60.0 / b.sr;
                    double ph = q / beats;
                    ph -= std::floor (ph);
                    if (ph < g.phase - 0.5) g.newRandom (rng);
                    g.phase = ph;
                }
                else g.advance (b.bpm / 60.0 / beats * n / b.sr, rng);
            }
            else g.advance ((double) b.baseReal[lfoRateDest (l)] * n / b.sr, rng);
            gLfoVal[l] = lfoShape (lp.shape, g.phase, g.held, g.prevHeld);
        }
    }

    int voiceLimit (const Block& b) const { return juce::jlimit (1, maxVoices, b.voices); }

    void noteOn (int n, float vel, const Block& b)
    {
        const bool canGlide = b.glide > 0.0005f;
        if (voiceLimit (b) == 1)
        {
            stack.erase (std::remove (stack.begin(), stack.end(), n), stack.end());
            stack.push_back (n);
            auto& v = voices[0];
            const bool overlapping = stack.size() > 1 && v.active && v.held;
            v.start (n, vel, v.active ? v.pitch : lastPitch, canGlide && (v.active || lastPitch >= 0), b.glide,
                     ! (b.legato && overlapping), b);
            v.age = ++counter;
            lastVoice = 0;
            lastPitch = (float) n;
            return;
        }

        const int limit = voiceLimit (b);
        int pick = -1;
        for (int i = 0; i < limit; ++i)
            if (! voices[(size_t) i].active) { pick = i; break; }
        if (pick < 0)
        {
            juce::uint64 best = ~(juce::uint64) 0;
            for (int pass = 0; pass < 2 && pick < 0; ++pass)
                for (int i = 0; i < limit; ++i)
                {
                    const auto& v = voices[(size_t) i];
                    if ((pass == 0 && ! v.held) || pass == 1)
                        if (v.age < best) { best = v.age; pick = i; }
                }
        }
        auto& v = voices[(size_t) pick];
        v.start (n, vel, lastPitch, canGlide && lastPitch >= 0.0f, b.glide, true, b);
        v.age = ++counter;
        lastVoice = pick;
        lastPitch = (float) n;
    }

    void noteOff (int n, const Block& b)
    {
        if (voiceLimit (b) == 1)
        {
            stack.erase (std::remove (stack.begin(), stack.end(), n), stack.end());
            auto& v = voices[0];
            if (v.note != n || ! v.active)
            {
                for (auto& o : voices) if (o.active && o.held && o.note == n) o.release (true);
                return;
            }
            if (! stack.empty())
            {
                v.start (stack.back(), v.vel, v.pitch, b.glide > 0.0005f, b.glide, false, b);
                lastPitch = (float) stack.back();
            }
            else if (sustain) { v.held = false; v.sustained = true; }
            else v.release();
            // voces que quedaron de un preset polifónico anterior con esta misma tecla
            for (size_t i = 1; i < voices.size(); ++i)
                if (voices[i].active && voices[i].held && voices[i].note == n) voices[i].release (true);
            return;
        }
        for (auto& v : voices)
            if (v.active && v.held && v.note == n)
            {
                if (sustain) { v.held = false; v.sustained = true; }
                else v.release();
            }
    }

    double sr = 44100.0;
    std::array<Voice, maxVoices> voices;
    Lfo glfo[numLfo];
    float gLfoVal[numLfo] {};
    std::vector<int> stack;
    bool sustain = false;
    int lastVoice = -1;
    float lastPitch = -1.0f;
    juce::uint64 counter = 0;
    juce::Random rng;
};
} // namespace rx
