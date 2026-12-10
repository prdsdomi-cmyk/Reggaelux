#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>
#include <vector>

namespace rx
{
inline juce::StringArray arpModeNames()   { return juce::StringArray { juce::String::fromUTF8 ("ARRIBA"), "ABAJO", "ARRIBA-ABAJO", "ALEATORIO", "ORDEN TOCADO", "ACORDE" }; }
inline juce::StringArray arpRateNames()   { return juce::StringArray { "1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32" }; }
inline juce::StringArray arpRhythmNames() { return juce::StringArray { "RECTO", "TRESILLO 3+3+2", "DEMBOW", "CONTRATIEMPO" }; }
inline double arpRateBeats (int i)
{
    static const double b[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return b[juce::jlimit (0, 5, i)];
}
// Patrones de 16 pasos sobre la rejilla del arpegiador
inline bool arpRhythmHit (int rhythm, int step16)
{
    switch (rhythm)
    {
        case 1:  { const int s = step16 % 8; return s == 0 || s == 3 || s == 6; }                     // 3+3+2
        case 2:  { static const bool m[16] = { 1,0,0,1, 1,0,1,0, 1,0,0,1, 1,0,1,0 }; return m[step16]; } // bombo + caja del dembow
        case 3:  return step16 % 4 == 2;                                                              // a contratiempo
        default: return true;
    }
}

struct ArpSettings
{
    bool on = false, latch = false;
    int mode = 0, rate = 3, octaves = 1, rhythm = 0;
    float gate = 0.6f, swing = 0.0f;
};

// Arpegiador: consume notas del MidiBuffer y lo reemplaza por la secuencia generada (precisión de muestra).
class Arp
{
public:
    std::atomic<int> displayStep { -1 }, displayNote { -1 };

    void reset()
    {
        held.clear(); physical.clear(); sounding.clear();
        lastK = std::numeric_limits<long long>::min(); idx = 0; startPending = false;
    }

    void process (juce::MidiBuffer& midi, int n, double sr, double bpm, double ppqStart, const ArpSettings& s)
    {
        out.clear();
        if (! s.on)
        {
            if (wasOn)   // al apagarlo, suelta lo que sonaba
            {
                for (int nn : sounding) out.addEvent (juce::MidiMessage::noteOff (1, nn), 0);
                reset();
                wasOn = false;
                displayStep.store (-1); displayNote.store (-1);
                for (const auto m : midi) out.addEvent (m.getMessage(), m.samplePosition);
                midi.swapWith (out);
            }
            return;
        }
        wasOn = true;
        settings = s;
        L = arpRateBeats (s.rate);
        const double dppq = bpm / (60.0 * sr);

        events.clear();
        for (const auto m : midi) events.push_back ({ juce::jlimit (0, n - 1, m.samplePosition), m.getMessage() });

        size_t e = 0;
        for (int i = 0; i < n; ++i)
        {
            const double ppq = ppqStart + i * dppq;
            while (e < events.size() && events[e].pos <= i) handle (events[e++].msg, i, ppq);
            if (startPending)
            {
                startPending = false;
                if (! held.empty()) step (lastK, i, ppq, true);
            }

            if (! sounding.empty() && ppq >= offPpq) releaseSounding (i);

            const long long k = (long long) std::floor (ppq / L);
            const double ts = (double) k * L + ((k & 1) ? (double) s.swing * L : 0.0);
            if (k != lastK && ppq >= ts)
            {
                lastK = k;
                if (! held.empty()) step (k, i, ppq, false);
            }
        }
        midi.swapWith (out);
    }

private:
    struct Held { int note; float vel; };
    struct Ev { int pos; juce::MidiMessage msg; };

    void handle (const juce::MidiMessage& m, int i, double ppq)
    {
        if (m.isNoteOn())
        {
            const int nn = m.getNoteNumber();
            if (settings.latch && physical.empty()) held.clear();
            if (std::find (physical.begin(), physical.end(), nn) == physical.end()) physical.push_back (nn);
            const bool wasEmpty = held.empty();
            if (std::none_of (held.begin(), held.end(), [nn] (const Held& h) { return h.note == nn; }))
                held.push_back ({ nn, m.getFloatVelocity() });
            if (wasEmpty)
            {
                // primera nota: suena ya, y el resto sigue la rejilla
                idx = 0;
                lastK = (long long) std::floor (ppq / L);
                startPending = true;   // espera a las demás notas del mismo instante (acordes)
            }
        }
        else if (m.isNoteOff())
        {
            const int nn = m.getNoteNumber();
            physical.erase (std::remove (physical.begin(), physical.end(), nn), physical.end());
            if (! settings.latch)
                held.erase (std::remove_if (held.begin(), held.end(), [nn] (const Held& h) { return h.note == nn; }), held.end());
            if (held.empty()) { releaseSounding (i); displayNote.store (-1); }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            releaseSounding (i);
            held.clear(); physical.clear();
            out.addEvent (m, i);
        }
        else
        {
            out.addEvent (m, i);   // pitch bend, CC, aftertouch… pasan directo
        }
    }

    void releaseSounding (int i)
    {
        for (int nn : sounding) out.addEvent (juce::MidiMessage::noteOff (1, nn), i);
        sounding.clear();
    }

    void play (int note, float vel, int i)
    {
        note = juce::jlimit (0, 127, note);
        out.addEvent (juce::MidiMessage::noteOn (1, note, juce::jlimit (0.05f, 1.0f, vel)), i);
        sounding.push_back (note);
        displayNote.store (note);
    }

    void step (long long k, int i, double ppq, bool force)
    {
        const int s16 = (int) (((k % 16) + 16) % 16);
        if (! arpRhythmHit (settings.rhythm, s16) && ! force) return;
        releaseSounding (i);
        displayStep.store (s16);

        // secuencia: notas (ordenadas o en orden tocado) repetidas por octavas
        std::vector<Held> base = held;
        if (settings.mode != 4)
            std::sort (base.begin(), base.end(), [] (const Held& a, const Held& b) { return a.note < b.note; });
        const int oct = juce::jlimit (1, 4, settings.octaves);
        const float accent = (s16 % 4 == 0) ? 1.0f : 0.82f;

        if (settings.mode == 5)   // acorde completo, subiendo de octava en cada paso
        {
            const int o = idx % oct;
            for (auto& h : base) play (h.note + 12 * o, h.vel * accent, i);
        }
        else
        {
            std::vector<Held> seq;
            for (int o = 0; o < oct; ++o)
                for (auto& h : base) seq.push_back ({ h.note + 12 * o, h.vel });
            const int m = (int) seq.size();
            int pos = 0;
            switch (settings.mode)
            {
                case 1:  pos = m - 1 - (idx % m); break;
                case 2:  { const int period = juce::jmax (1, 2 * m - 2); const int q = idx % period; pos = m > 1 ? (q < m ? q : period - q) : 0; break; }
                case 3:  pos = rng.nextInt (m); break;
                default: pos = idx % m; break;
            }
            play (seq[(size_t) pos].note, seq[(size_t) pos].vel * accent, i);
        }
        ++idx;
        offPpq = ppq + juce::jmax (0.03, (double) settings.gate) * L * ((k & 1) ? (1.0 - settings.swing) : 1.0);
    }

    ArpSettings settings;
    std::vector<Held> held;
    std::vector<int> physical, sounding;
    std::vector<Ev> events;
    juce::MidiBuffer out;
    juce::Random rng;
    long long lastK = std::numeric_limits<long long>::min();
    int idx = 0;
    double L = 0.25, offPpq = 0.0;
    bool wasOn = false, startPending = false;
};
} // namespace rx
