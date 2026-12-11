#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static void run (ReggaeluxProcessor& p, juce::AudioBuffer<float>& buf, int blocks, std::vector<std::pair<int, juce::MidiMessage>> ev,
                 float& peak, double& rms, bool& bad)
{
    peak = 0; rms = 0; bad = false; long cnt = 0;
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        for (auto& e : ev) if (e.first == b) midi.addEvent (e.second, 0);
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c)
            for (int s = 0; s < buf.getNumSamples(); ++s)
            {
                const float v = buf.getSample (c, s);
                if (! std::isfinite (v)) bad = true;
                peak = juce::jmax (peak, std::abs (v));
                rms += v * v; ++cnt;
            }
    }
    rms = std::sqrt (rms / juce::jmax (1L, cnt));
}

static void exportSamples (const juce::File& dir)
{
    juce::SharedResourcePointer<rx::SampleBank> bank;
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    bank->waitUntilReady();
    printf ("biblioteca de samples: %d sonidos en %.0f ms\n", rx::numFactorySamples, juce::Time::getMillisecondCounterHiRes() - t0);
    dir.createDirectory();
    juce::WavAudioFormat wav;
    size_t bytes = 0;
    for (int i = 0; i < rx::numFactorySamples; ++i)
    {
        const auto* sd = bank->get (i);
        bytes += (size_t) sd->buf.getNumSamples() * (size_t) sd->buf.getNumChannels() * sizeof (float);
        auto f = dir.getChildFile (juce::String (i).paddedLeft ('0', 2) + "_" + sd->name.replaceCharacters (" !/", "___") + ".wav");
        f.deleteFile();
        std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.release(), sd->sr, (unsigned) sd->buf.getNumChannels(), 24, {}, 0));
        w->writeFromAudioSampleBuffer (sd->buf, 0, sd->buf.getNumSamples());
        printf ("S %02d %-18s %.2fs ch%d raiz %.1f loop %d-%d\n", i, sd->name.toRawUTF8(), sd->buf.getNumSamples() / sd->sr,
                sd->buf.getNumChannels(), sd->root, sd->loopStart, sd->loopEnd);
    }
    printf ("memoria de la biblioteca: %.1f MB\n", (double) bytes / 1.0e6);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 3 && juce::String (argv[3]) == "audit")
    {
        std::unique_ptr<juce::AudioProcessor> base2 (createPluginFilter());
        auto* q = dynamic_cast<ReggaeluxProcessor*> (base2.get());
        q->waitForFactorySamples();
        const double sr = 48000.0; const int bs = 256;
        q->setPlayConfigDetails (0, 2, sr, bs); q->prepareToPlay (sr, bs);
        juce::AudioBuffer<float> b (2, bs);
        auto names = q->getPresetNames();
        auto render = [&] (int blocks, std::vector<std::pair<int, juce::MidiMessage>> ev, std::vector<float>* mono)
        {
            float pk = 0;
            for (int k = 0; k < blocks; ++k)
            {
                juce::MidiBuffer m; for (auto& e : ev) if (e.first == k) m.addEvent (e.second, 0);
                b.clear(); q->processBlock (b, m);
                for (int i = 0; i < bs; ++i) { const float v = b.getSample (0, i); pk = juce::jmax (pk, std::abs (v)); if (mono) mono->push_back (v + b.getSample (1, i)); }
            }
            return pk;
        };
        auto pitchOf = [&] (const std::vector<float>& x) -> double
        {
            // autocorrelación normalizada 40..2000 Hz sobre 4096 muestras desde 30 ms
            const int st = 1440, N = 4096; if ((int) x.size() < st + N + 1300) return 0;
            double best = 0; int bl = 0;
            for (int L = 24; L < 1200; ++L)
            {
                double a = 0, e1 = 0, e2 = 0;
                for (int i = 0; i < N; ++i) { a += x[st+i] * x[st+i+L]; e1 += x[st+i]*x[st+i]; e2 += x[st+i+L]*x[st+i+L]; }
                const double c = a / std::sqrt (e1 * e2 + 1e-12);
                if (c > best + 0.02 || (bl == 0 && c > 0.8)) { best = c; bl = L; if (c > 0.93) break; }
            }
            return bl ? sr / bl : 0;
        };
        if (argc > 4 && juce::String (argv[4]) == "switch")
        {
            int bad = 0;
            for (int i = 0; i + 1 < names.size(); ++i)
            {
                for (int mode = 0; mode < 2; ++mode)
                {
                    q->loadPreset (i);
                    render (600, { { 0, juce::MidiMessage::allSoundOff (1) } }, nullptr);
                    render (30, { { 0, juce::MidiMessage::noteOn (1, 60, 0.9f) }, { 0, juce::MidiMessage::noteOn (1, 64, 0.9f) } }, nullptr);
                    if (mode == 0) { q->loadPreset (i + 1); render (30, { { 0, juce::MidiMessage::noteOff (1, 60) }, { 0, juce::MidiMessage::noteOff (1, 64) } }, nullptr); }
                    else { render (2, { { 0, juce::MidiMessage::noteOff (1, 60) }, { 0, juce::MidiMessage::noteOff (1, 64) } }, nullptr); q->loadPreset (i + 1); }
                    render (1700, {}, nullptr);
                    const float tail = render (40, {}, nullptr);
                    if (tail > 0.002f) { ++bad; printf ("PEGADO %s %s -> %s  cola %.4f\n", mode == 0 ? "(tecla pulsada al cambiar)" : "(tras soltar)", names[i].toRawUTF8(), names[i + 1].toRawUTF8(), tail); }
                }
            }
            printf ("cambios con nota pegada: %d\n", bad);
            return 0;
        }
        for (int i = 0; i < names.size(); ++i)
        {
            q->loadPreset (i);
            render (400, { { 0, juce::MidiMessage::allSoundOff (1) } }, nullptr);
            const float idle = render (200, {}, nullptr);               // sin teclas
            std::vector<float> lo, hi;
            const float p48 = render (120, { { 0, juce::MidiMessage::noteOn (1, 48, 0.9f) }, { 100, juce::MidiMessage::noteOff (1, 48) } }, &lo);
            render (400, { { 0, juce::MidiMessage::allSoundOff (1) } }, nullptr);
            const float p72 = render (120, { { 0, juce::MidiMessage::noteOn (1, 72, 0.9f) }, { 100, juce::MidiMessage::noteOff (1, 72) } }, &hi);
            // ¿se apaga solo tras soltar? (8 s después de soltar la tecla)
            render (1500, {}, nullptr);
            const float tail = render (40, {}, nullptr);
            const double f1 = pitchOf (lo), f2 = pitchOf (hi);
            const double ratio = (f1 > 0 && f2 > 0) ? f2 / f1 : 0;
            juce::String fl;
            if (idle > 0.002f) fl << " SUENA-SIN-TECLAS";
            if (p48 < 0.01f || p72 < 0.01f) fl << " MUDO";
            if (tail > 0.002f) fl << " NO-SE-APAGA";
            printf ("%-20s %-30s idle %.4f p48 %.3f p72 %.3f cola %.4f  f %.0f/%.0f ratio %.2f%s\n", q->presetCategory (i).toRawUTF8(), names[i].toRawUTF8(),
                    idle, p48, p72, tail, f1, f2, ratio, fl.toRawUTF8());
        }
        return 0;
    }
    if (argc > 3 && juce::String (argv[3]) == "tables")
    {
        juce::SharedResourcePointer<rx::FullWavetableBank> b;
        juce::FileOutputStream os (juce::File (argv[2]).getChildFile ("tables.f32"));
        os.setPosition (0); os.truncate();
        for (int t = 32; t < (int) b->tables.size(); ++t)
            for (int f : { 0, 8, 16, 31 })
                os.write (b->tables[(size_t) t]->table (f, 0), sizeof (float) * rx::Wavetable::size);
        printf ("%d tablas\n", (int) b->tables.size());
        return 0;
    }
    if (argc > 3 && juce::String (argv[3]) == "samples") { exportSamples (juce::File (argv[2]).getChildFile ("samples")); return 0; }
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    std::unique_ptr<juce::AudioProcessor> base (createPluginFilter());
    printf ("arranque (genera wavetables): %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - t0);
    auto* p = dynamic_cast<ReggaeluxProcessor*> (base.get());
    p->waitForFactorySamples();
    const double sr = 44100.0; const int bs = 512;
    p->setPlayConfigDetails (0, 2, sr, bs);
    p->prepareToPlay (sr, bs);
    juce::AudioBuffer<float> buf (2, bs);

    auto names = p->getPresetNames();
    for (int i = 0; i < names.size(); ++i)
    {
        p->loadPreset (i);
        float peak; double rms; bool bad;
        std::vector<std::pair<int, juce::MidiMessage>> ev {
            { 0, juce::MidiMessage::noteOn (1, 45, 0.9f) }, { 25, juce::MidiMessage::noteOn (1, 52, 0.8f) },
            { 50, juce::MidiMessage::noteOn (1, 57, 0.7f) }, { 60, juce::MidiMessage::noteOff (1, 45) },
            { 90, juce::MidiMessage::noteOff (1, 52) }, { 100, juce::MidiMessage::noteOff (1, 57) } };
        run (*p, buf, 140, ev, peak, rms, bad);
        const char* flag = bad ? "NaN!!" : (peak < 0.03f ? "MUDO?" : (rms > 0.35 ? "FUERTE?" : (rms < 0.012 ? "BAJO?" : "ok")));
        printf ("%-20s %-28s pico %.3f  rms %.3f  %s\n", p->presetCategory (i).toRawUTF8(), names[i].toRawUTF8(), peak, rms, flag);
        float pk2; double r2; bool b2;
        run (*p, buf, 600, { { 0, juce::MidiMessage::allSoundOff (1) } }, pk2, r2, b2);
    }

    // ---- ARPEGIADOR: acorde Do-Mi-Sol sostenido 2 s a 120 BPM (sin host = reloj libre) ----
    for (int i = 0; i < names.size(); ++i)
    {
        if (p->presetCategory (i) != "ARPS Y SECUENCIAS") continue;
        p->loadPreset (i);
        juce::String seq; int ons = 0;
        for (int b = 0; b < 172; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) for (int nn : { 60, 64, 67 }) midi.addEvent (juce::MidiMessage::noteOn (1, nn, 0.9f), 0);
            if (b == 171) for (int nn : { 60, 64, 67 }) midi.addEvent (juce::MidiMessage::noteOff (1, nn), 0);
            p->processBlock (buf, midi);
            for (const auto m : midi)
                if (m.getMessage().isNoteOn()) { ++ons; if (ons <= 12) seq << m.getMessage().getNoteNumber() << " "; }
        }
        float pk; double r; bool bd;
        run (*p, buf, 200, {}, pk, r, bd);
        printf ("ARP %-26s notas en 2s: %3d  [%s]  cola pico %.3f\n", names[i].toRawUTF8(), ons, seq.toRawUTF8(), pk);
    }

    // ---- CPU: 8 notas, 3 osciladores con unison 8 = 192 osciladores ----
    p->loadPreset (0);
    for (auto id : { "o2_on", "o3_on" }) p->setParam (id, 1);
    for (auto id : { "o1_uni", "o2_uni", "o3_uni" }) p->setParam (id, 8);
    p->setParam ("f2_on", 1); p->setParam ("voices", 16);
    for (auto id : { "cho_on", "dly_on", "rev_on", "dist_on", "pha_on" }) p->setParam (id, 1);
    p->setParam ("e1_s", 1.0f);
    std::vector<std::pair<int, juce::MidiMessage>> chord;
    for (int k = 0; k < 8; ++k) chord.push_back ({ 0, juce::MidiMessage::noteOn (1, 48 + k * 3, 0.8f) });
    const int blocks = (int) (10.0 * sr / bs);
    float peak; double rms; bool bad;
    const double c0 = juce::Time::getMillisecondCounterHiRes();
    run (*p, buf, blocks, chord, peak, rms, bad);
    const double ms = juce::Time::getMillisecondCounterHiRes() - c0;
    printf ("CPU peor caso (8 voces x 3 osc x unison 8 + 2 filtros + 5 efectos): %.1f%% de un nucleo  voces=%d  %s\n",
            100.0 * ms / 10000.0, p->activeVoices.load(), bad ? "NaN!!" : "ok");

    // ---- importar wavetable + estado ----
    {
        juce::File wav (juce::String (argv[2]) + "/prueba-wt.wav");
        wav.deleteFile();
        juce::AudioBuffer<float> wt (1, 2048 * 4);
        for (int f = 0; f < 4; ++f)
            for (int n = 0; n < 2048; ++n)
                wt.setSample (0, f * 2048 + n, std::sin (juce::MathConstants<float>::twoPi * n / 2048.0f * (1 + f * 3)) * 0.8f);
        {
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (wav), 44100, 1, 16, {}, 0));
            w->writeFromAudioSampleBuffer (wt, 0, wt.getNumSamples());
        }
        const bool ok = p->importWavetable (1, wav);
        const auto* t = p->tableForOsc (1);
        printf ("importar wav: %s, frames=%d, nombre=%s\n", ok ? "ok" : "FALLO", t ? t->numFrames : 0, t ? t->name.toRawUTF8() : "-");
        p->setParam ("o2_on", 1); p->setParam ("o2_pos", 0.42f); p->setParam ("m3_amt", -0.55f);
        juce::MemoryBlock state;
        p->getStateInformation (state);
        p->loadPreset (2);
        p->setStateInformation (state.getData(), (int) state.getSize());
        printf ("estado: o2_pos=%.2f (esperado 0.42)  m3_amt=%.2f (esperado -0.55)  wt osc2=%s\n",
                p->apvts.getRawParameterValue ("o2_pos")->load(), p->apvts.getRawParameterValue ("m3_amt")->load(),
                p->tableForOsc (1)->name.toRawUTF8());
    }

    // ---- editor de wavetables ----
    rx::WtModel demo;
    {
        using namespace rx;
        constexpr float twoPi = juce::MathConstants<float>::twoPi;
        auto mk = [] (int pos, std::function<float (float)> f)
        {
            WtKey k; k.pos = pos;
            for (int n = 0; n < Wavetable::size; ++n) k.wave[(size_t) n] = f ((float) n / Wavetable::size);
            return k;
        };
        demo.name = "PERREO MORPH";
        demo.keys.push_back (mk (0,  [twoPi] (float x) { return std::sin (twoPi * x); }));
        demo.keys.push_back (mk (20, [twoPi] (float x) { return std::sin (twoPi * x + 2.5f * std::sin (twoPi * 3 * x)); }));
        demo.keys.push_back (mk (31, [] (float x) { return 2.0f * x - 1.0f; }));
        demo.keys.push_back (mk (63, [] (float x) { return x < 0.3f ? 1.0f : -0.6f; }));

        double t = juce::Time::getMillisecondCounterHiRes();
        auto tab = demo.render();
        const double msX = juce::Time::getMillisecondCounterHiRes() - t;
        auto spec = demo; spec.interp = WtModel::spectral;
        t = juce::Time::getMillisecondCounterHiRes();
        auto tab2 = spec.render();
        const double msS = juce::Time::getMillisecondCounterHiRes() - t;
        bool finite = true;
        for (float v : tab2->data) if (! std::isfinite (v)) finite = false;
        printf ("render editor: crossfade %.1f ms, espectral %.1f ms, frames=%d, finito=%s\n", msX, msS, tab->numFrames, finite ? "ok" : "FALLO");

        const auto b64 = demo.toBase64();
        const auto back = WtModel::fromBase64 (b64);
        float err = 0.0f;
        for (size_t i = 0; i < back.keys.size(); ++i)
            for (int n = 0; n < Wavetable::size; ++n)
                err = juce::jmax (err, std::abs (back.keys[i].wave[(size_t) n] - demo.keys[i].wave[(size_t) n]));
        printf ("serializar: %d KB, keys=%d, error max=%.5f, nombre=%s\n", b64.length() / 1024, (int) back.keys.size(), err, back.name.toRawUTF8());

        // ruta asíncrona (como al dibujar)
        const int v0 = p->tableVersion (2);
        t = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 20; ++i) { auto m = demo; m.keys[1].pos = 10 + i; p->setWavetableModel (2, m); }
        while (p->tableVersion (2) == v0 && juce::Time::getMillisecondCounterHiRes() - t < 3000)
        {
            p->installReadyTables();
            juce::Thread::sleep (2);
        }
        juce::Thread::sleep (100);
        p->installReadyTables();
        printf ("async: instalada en %.0f ms, versiones=%d, keys[1].pos final=%d (esperado 29)\n",
                juce::Time::getMillisecondCounterHiRes() - t, p->tableVersion (2) - v0, p->getWavetableModel (2).keys[1].pos);
        p->setParam ("o3_on", 1);
        float pk; double rr; bool bad;
        run (*p, buf, 100, { { 0, juce::MidiMessage::noteOn (1, 48, 1.0f) } }, pk, rr, bad);
        p->collectGarbage();
        printf ("audio con tabla editada: pico %.3f %s\n", pk, bad ? "NaN!" : "ok");
        run (*p, buf, 10, { { 0, juce::MidiMessage::allNotesOff (1) } }, pk, rr, bad);

        juce::MemoryBlock st;
        p->getStateInformation (st);
        p->loadPreset (0);
        p->setStateInformation (st.getData(), (int) st.getSize());
        printf ("estado editor: osc3=%s keys=%d, estado %d KB\n", p->tableForOsc (2)->name.toRawUTF8(),
                (int) p->getWavetableModel (2).keys.size(), (int) st.getSize() / 1024);
    }

    // ---- capturas ----
    p->loadPreset (1);
    float pk; double r; bool b;
    run (*p, buf, 600, { { 0, juce::MidiMessage::allSoundOff (1) } }, pk, r, b);
    run (*p, buf, 12, { { 0, juce::MidiMessage::noteOn (1, 57, 1.0f) }, { 0, juce::MidiMessage::noteOn (1, 64, 1.0f) } }, pk, r, b);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* re = dynamic_cast<ReggaeluxEditor*> (ed.get());
    const char* pages[] = { "sinte", "efectos", "matriz", "ajustes", "presets" };
    for (int i = 0; i < 5; ++i)
    {
        re->showPage (i);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.6f);
        juce::File out (juce::String (argv[1]) + "-" + pages[i] + ".png");
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    {
        // sampler con un sonido de fábrica
        auto names2 = p->getPresetNames();
        for (int i = 0; i < names2.size(); ++i) if (names2[i] == "CUATRO + PAD CÁLIDO") p->loadPreset (i);
        re->showPage (0);
        std::function<void (juce::Component*)> clickSampler = [&] (juce::Component* c)
        {
            for (auto* ch : c->getChildren())
            {
                if (auto* bt = dynamic_cast<juce::Button*> (ch); bt != nullptr && bt->getButtonText() == "SAMPLER" && bt->onClick) { bt->onClick(); return; }
                clickSampler (ch);
            }
        };
        clickSampler (ed.get());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.6f);
        juce::File out (juce::String (argv[1]) + "-sampler.png");
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    {
        // calidad del texto al redimensionar: ventana pequeña y grande, pantalla normal (1x) y retina (2x)
        const std::pair<int, float> sizes[] = { { 980, 1.0f }, { 980, 2.0f }, { 2400, 1.0f } };
        for (auto& sz : sizes)
        {
            ed->setSize (sz.first, juce::roundToInt (sz.first * 709.0 / 1260.0));
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, sz.second);
            juce::File out (juce::String (argv[1]) + "-escala-" + juce::String (sz.first) + "-" + juce::String ((int) sz.second) + "x.png");
            out.deleteFile();
            juce::FileOutputStream os (out);
            juce::PNGImageFormat().writeImageToStream (img, os);
        }
        ed->setSize (1260, 709);
    }
    p->setWavetableModel (0, demo, true);
    p->setParam ("o1_pos", 31.0f / 63.0f);
    re->showPage (0);
    re->openWavetableEditor (0);
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.6f);
        juce::File out (juce::String (argv[1]) + "-wteditor.png");
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    ed.reset();
    return 0;
}
