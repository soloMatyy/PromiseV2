#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>

// Sample caricato dall'utente (creato sul thread dei messaggi, letto dal thread audio)
struct SampleData
{
    juce::AudioBuffer<float> data;     // 1 o 2 canali
    double sampleRate = 44100.0;
    int length = 0;
    juce::String name;
};

// Fotografia dei parametri del modulo, presa a ogni blocco audio
struct GranularSettings
{
    bool on = false, reverse = false, freeze = false, hold = false;
    int mode = 0;            // 0 = Hold, 1 = Step, 2 = Keys
    int env = 0;             // 0 Hann, 1 Triangle, 2 Trapezoid, 3 Gauss
    int steps = 16;          // celle usate nel sequencer (max 64)
    int div = 2;             // 0 = 1/4, 1 = 1/8, 2 = 1/16, 3 = 1/32
    float sizeMs = 120.0f, pos = 0.0f, density = 20.0f, pitch = 0.0f;
    float rpos = 0.1f, rpitch = 0.0f, rsize = 0.1f, spread = 0.5f;
    std::array<bool, 64> cells {};
};

struct MidiEv
{
    int pos = 0;
    int note = 0;
    bool on = false;
};

// Motore granulare: pool fisso di grani, nessuna allocazione nel callback audio.
class GranularEngine
{
public:
    static constexpr int maxGrains = 64;

    void prepare (double sr)
    {
        sampleRate = sr;
        constexpr double pi = 3.14159265358979323846;
        const double g0 = std::exp (-0.5 * std::pow (0.5 / 0.18, 2.0));

        for (int i = 0; i <= kWin; ++i)
        {
            const double x = (double) i / (double) kWin;
            win[0][(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * pi * x));                  // Hann
            win[1][(size_t) i] = (float) (1.0 - std::abs (2.0 * x - 1.0));                       // Triangle
            win[2][(size_t) i] = (float) std::min (1.0, std::min (x, 1.0 - x) / 0.25);           // Trapezoid
            win[3][(size_t) i] = (float) ((std::exp (-0.5 * std::pow ((x - 0.5) / 0.18, 2.0)) - g0) / (1.0 - g0)); // Gauss
        }
        reset();
    }

    void reset()
    {
        for (auto& g : grains)
            g.active = false;
        held.fill (false);
        heldCount = 0;
        elapsed = 0.0;
        noteElapsed.fill (0.0);
        spawnAcc = 1.0;
        lastCell = -1;
        prevGate = false;
        for (auto& v : viz)
            v.store (-1.0f);
    }

    // solo dal thread audio
    void setSample (const SampleData* s) { sample = s; }
    bool hasSample() const { return sample != nullptr && sample->length >= 64; }

    // posizione normalizzata (0..1) del grano i, oppure -1 se spento: serve solo alla grafica
    float vizPos (int i) const { return viz[(size_t) i].load (std::memory_order_relaxed); }

    // Scrive il segnale granulare in outL/outR (gia' azzerati). Ritorna true se ha prodotto grani.
    bool process (float* outL, float* outR, int n, const GranularSettings& s,
                  double ppq, double ppqPerSample, const MidiEv* ev, int numEv)
    {
        int evIdx = 0;

        if (! hasSample() || (! s.on && ! anyActive()))
        {
            for (; evIdx < numEv; ++evIdx)
                handleMidi (ev[evIdx]);
            if (! hasSample() || ! anyActive())
                clearViz();
            return false;
        }

        const double sr = sampleRate;
        const int N = sample->length;
        const double srRatio = sample->sampleRate / sr;
        const double lengthHost = (double) N / srRatio;   // durata del sample in campioni host
        const float* dL = sample->data.getReadPointer (0);
        const float* dR = sample->data.getNumChannels() > 1 ? sample->data.getReadPointer (1) : dL;

        static const double divQ[4] = { 1.0, 0.5, 0.25, 0.125 };
        const double stepQ = divQ[juce::jlimit (0, 3, s.div)];
        const int steps = juce::jlimit (1, 64, s.steps);
        bool produced = false;

        for (int i = 0; i < n; ++i)
        {
            while (evIdx < numEv && ev[evIdx].pos <= i)
                handleMidi (ev[evIdx++]);

            // ---- gate e posizione di lettura, secondo la modalita' ----
            bool gate = false;
            double center = 0.0;

            if (s.on)
            {
                if (s.mode == 0)            // HOLD: grani continui finche' una nota (o il tasto HOLD) e' attivo
                {
                    gate = heldCount > 0 || s.hold;
                    if (gate && ! prevGate)
                        elapsed = 0.0;
                    center = frac (s.pos + elapsed / lengthHost);
                    if (gate && ! s.freeze)
                        elapsed += 1.0;
                }
                else if (s.mode == 1)       // STEP: sequencer a tempo, una cella = una fetta del sample
                {
                    const double stepPos = (ppq + (double) i * ppqPerSample) / stepQ;
                    const auto si = (int64_t) std::floor (stepPos);
                    const int cell = (int) (((si % steps) + steps) % steps);
                    if (cell != lastCell)
                    {
                        lastCell = cell;
                        elapsed = 0.0;
                    }
                    gate = s.cells[(size_t) cell];
                    center = frac (s.pos + (double) cell / (double) steps + elapsed / lengthHost);
                    if (gate && ! s.freeze)
                        elapsed += 1.0;
                }
                else                        // KEYS: ogni nota suona una fetta diversa
                {
                    gate = heldCount > 0;
                    if (! s.freeze)
                        for (int k = 0; k < heldCount; ++k)
                            noteElapsed[(size_t) heldList[(size_t) k]] += 1.0;
                }
            }
            prevGate = gate;

            // ---- nascita dei grani ----
            if (gate)
            {
                spawnAcc += (double) s.density / sr;
                while (spawnAcc >= 1.0)
                {
                    spawnAcc -= 1.0;
                    double c = center;
                    if (s.mode == 2 && heldCount > 0)
                    {
                        const int note = heldList[(size_t) (rr++ % (unsigned) heldCount)];
                        const int slice = (((note - 36) % steps) + steps) % steps;
                        c = frac (s.pos + (double) slice / (double) steps + noteElapsed[(size_t) note] / lengthHost);
                    }
                    spawn (c, s, N, srRatio);
                }
            }
            else
                spawnAcc = 1.0;   // il primo grano parte subito alla prossima pressione

            // ---- somma dei grani attivi ----
            float oL = 0.0f, oR = 0.0f;
            for (auto& g : grains)
            {
                if (! g.active)
                    continue;

                const float w = windowAt (g.env, (float) g.age / (float) g.len) * g.amp;
                const int i0 = juce::jlimit (0, N - 1, (int) g.pos);
                const int i1 = (i0 + 1 >= N) ? 0 : i0 + 1;
                const float fr = (float) (g.pos - (double) i0);
                const float sl = dL[i0] + (dL[i1] - dL[i0]) * fr;
                const float sR = dR[i0] + (dR[i1] - dR[i0]) * fr;
                oL += sl * w * g.gl;
                oR += sR * w * g.gr;

                g.pos += g.inc;
                if (g.pos >= (double) N)      g.pos -= (double) N;
                else if (g.pos < 0.0)         g.pos += (double) N;
                if (++g.age >= g.len)
                    g.active = false;
                produced = true;
            }

            outL[i] = std::tanh (oL);
            outR[i] = std::tanh (oR);
        }

        // posizioni dei grani per la grafica
        for (size_t k = 0; k < grains.size(); ++k)
            viz[k].store (grains[k].active ? (float) (grains[k].pos / (double) N) : -1.0f, std::memory_order_relaxed);

        return produced;
    }

private:
    struct Grain
    {
        bool active = false;
        double pos = 0.0, inc = 1.0;
        int age = 0, len = 1, env = 0;
        float amp = 1.0f, gl = 1.0f, gr = 1.0f;
    };

    static constexpr int kWin = 1024;

    static double frac (double x) { return x - std::floor (x); }

    bool anyActive() const
    {
        for (const auto& g : grains)
            if (g.active)
                return true;
        return false;
    }

    void clearViz()
    {
        for (auto& v : viz)
            v.store (-1.0f, std::memory_order_relaxed);
    }

    float windowAt (int env, float x) const
    {
        const float f = x * (float) kWin;
        const int i0 = juce::jlimit (0, kWin - 1, (int) f);
        const float fr = f - (float) i0;
        const auto& t = win[(size_t) env];
        return t[(size_t) i0] + (t[(size_t) i0 + 1] - t[(size_t) i0]) * fr;
    }

    void handleMidi (const MidiEv& e)
    {
        if (e.note < 0 || e.note > 127)
            return;

        if (e.on)
        {
            if (! held[(size_t) e.note] && heldCount < (int) heldList.size())
            {
                held[(size_t) e.note] = true;
                heldList[(size_t) heldCount++] = e.note;
                noteElapsed[(size_t) e.note] = 0.0;
            }
        }
        else if (held[(size_t) e.note])
        {
            held[(size_t) e.note] = false;
            for (int k = 0; k < heldCount; ++k)
                if (heldList[(size_t) k] == e.note)
                {
                    for (int j = k; j < heldCount - 1; ++j)
                        heldList[(size_t) j] = heldList[(size_t) j + 1];
                    --heldCount;
                    break;
                }
        }
    }

    void spawn (double centerNorm, const GranularSettings& s, int N, double srRatio)
    {
        Grain* g = nullptr;
        for (auto& x : grains)
            if (! x.active)
            {
                g = &x;
                break;
            }
        if (g == nullptr)
            return;   // pool pieno: salto questo grano

        const float sizeMs = juce::jlimit (3.0f, 1500.0f, s.sizeMs * (1.0f + (rng.nextFloat() * 2.0f - 1.0f) * s.rsize));
        g->len = juce::jmax (32, (int) ((double) sizeMs * 0.001 * sampleRate));

        double pn = centerNorm + (double) ((rng.nextFloat() * 2.0f - 1.0f) * s.rpos * 0.5f);
        pn -= std::floor (pn);

        const float semis = s.pitch + (rng.nextFloat() * 2.0f - 1.0f) * s.rpitch;
        double inc = std::pow (2.0, (double) semis / 12.0) * srRatio;
        if (s.reverse)
            inc = -inc;

        double start = pn * (double) N - 0.5 * (double) g->len * inc;   // il grano e' centrato sulla posizione
        start -= (double) N * std::floor (start / (double) N);

        const float pan = (rng.nextFloat() * 2.0f - 1.0f) * s.spread;
        const float ang = (pan + 1.0f) * 0.78539816f;
        g->gl = std::cos (ang) * 1.41421356f;
        g->gr = std::sin (ang) * 1.41421356f;

        const float overlap = s.density * sizeMs * 0.001f;
        g->amp = 1.0f / std::sqrt (juce::jmax (1.0f, overlap));

        g->pos = start;
        g->inc = inc;
        g->age = 0;
        g->env = juce::jlimit (0, 3, s.env);
        g->active = true;
    }

    double sampleRate = 44100.0;
    const SampleData* sample = nullptr;

    std::array<Grain, maxGrains> grains {};
    std::array<std::array<float, kWin + 1>, 4> win {};
    std::array<std::atomic<float>, maxGrains> viz {};

    std::array<bool, 128> held {};
    std::array<int, 16> heldList {};
    int heldCount = 0;
    std::array<double, 128> noteElapsed {};
    unsigned rr = 0;

    double elapsed = 0.0, spawnAcc = 1.0;
    int lastCell = -1;
    bool prevGate = false;

    juce::Random rng;
};
