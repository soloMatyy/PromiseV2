#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>

// Fotografia dei parametri del modulo, presa a ogni blocco audio
struct GranularSettings
{
    bool on = false, reverse = false, freeze = false;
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

// Granulatore in tempo reale: registra l'audio della traccia in un buffer circolare
// e lo ricompone con un pool fisso di grani (nessuna allocazione nel callback audio).
class GranularEngine
{
public:
    static constexpr int maxGrains = 64;
    static constexpr int kBins = 256;
    static constexpr double kWindowSec = 4.0;   // POSITION arriva fino a 4 secondi indietro

    void prepare (double sr)
    {
        sampleRate = sr;
        bufLen = juce::nextPowerOfTwo ((int) (sr * 9.0));
        mask = (int64_t) bufLen - 1;
        buf.setSize (2, bufLen);
        buf.clear();
        windowSamples = kWindowSec * sr;
        binLen = juce::jmax (1, (int) (windowSamples / kBins));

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
        activeCount = 0;
        held.fill (false);
        heldCount = 0;
        writeAbs = 0;
        anchor = 0.0;
        spawnAcc = 1.0;
        lastCell = -1;
        binAcc = 0.0f;
        binCount = 0;
        binIdx.store (0);
        for (auto& b : bins) b.store (0.0f);
        for (auto& v : viz) v.store (-1.0f);
    }

    // --- solo per la grafica (valori atomici) ---
    float bin (int k) const   // 0 = il piu' vecchio, kBins-1 = adesso
    {
        return bins[(size_t) ((binIdx.load (std::memory_order_relaxed) + k) % kBins)].load (std::memory_order_relaxed);
    }
    float grainDelay (int i) const { return viz[(size_t) i].load (std::memory_order_relaxed); }   // frazione della finestra, -1 = spento

    // inL/inR = audio della traccia; outL/outR = suono granulare; outGate = 1 quando il modulo sta suonando.
    // outL/outR/outGate devono essere gia' azzerati. Ritorna true se c'e' stato almeno un grano attivo.
    bool process (const float* inL, const float* inR, float* outL, float* outR, float* outGate, int n,
                  const GranularSettings& s, double ppq, double ppqPerSample, const MidiEv* ev, int numEv)
    {
        float* bL = buf.getWritePointer (0);
        float* bR = buf.getWritePointer (1);
        const double sr = sampleRate;

        static const double divQ[4] = { 1.0, 0.5, 0.25, 0.125 };
        const double stepQ = divQ[juce::jlimit (0, 3, s.div)];
        const int steps = juce::jlimit (1, 64, s.steps);
        const double posDelay = (double) s.pos * windowSamples;
        const bool frozen = s.on && s.freeze;
        bool produced = false;
        int evIdx = 0;

        for (int i = 0; i < n; ++i)
        {
            while (evIdx < numEv && ev[evIdx].pos <= i)
                handleMidi (ev[evIdx++]);

            // ---- registra l'audio in ingresso (si ferma con FREEZE) ----
            if (! frozen)
            {
                const float a = inL[i], b = inR[i];
                bL[writeAbs & mask] = a;
                bR[writeAbs & mask] = b;
                binAcc = juce::jmax (binAcc, std::abs (a), std::abs (b));
                if (++binCount >= binLen)
                {
                    const int bi = binIdx.load (std::memory_order_relaxed);
                    bins[(size_t) bi].store (binAcc, std::memory_order_relaxed);
                    binIdx.store ((bi + 1) % kBins, std::memory_order_relaxed);
                    binAcc = 0.0f;
                    binCount = 0;
                }
                ++writeAbs;
            }

            // ---- gate e punto di lettura, secondo la modalita' ----
            bool gate = false;
            double centerAbs = (double) writeAbs - posDelay;   // Hold: segue l'audio che sta passando

            if (s.on)
            {
                if (s.mode == 0)            // HOLD: texture continua dall'audio della traccia
                    gate = true;
                else if (s.mode == 1)       // STEP: a ogni cella accesa ripete il momento appena trascorso
                {
                    const double stepPos = (ppq + (double) i * ppqPerSample) / stepQ;
                    const auto si = (int64_t) std::floor (stepPos);
                    const int cell = (int) (((si % steps) + steps) % steps);
                    if (cell != lastCell)
                    {
                        lastCell = cell;
                        anchor = (double) writeAbs;   // il punto da cui parte il frammento ripetuto
                    }
                    gate = s.cells[(size_t) cell];
                    centerAbs = anchor - posDelay;
                }
                else                        // KEYS: ogni nota MIDI pesca un frammento diverso degli ultimi secondi
                    gate = heldCount > 0;
            }
            outGate[i] = gate ? 1.0f : 0.0f;

            // ---- nascita dei grani ----
            if (gate)
            {
                spawnAcc += (double) s.density / sr;
                while (spawnAcc >= 1.0)
                {
                    spawnAcc -= 1.0;
                    double c = centerAbs;
                    if (s.mode == 2 && heldCount > 0)
                    {
                        const int note = heldList[(size_t) (rr++ % (unsigned) heldCount)];
                        const int slice = (((note - 36) % steps) + steps) % steps;
                        double f = (double) s.pos + (double) slice / (double) steps;
                        f -= std::floor (f);
                        c = (double) writeAbs - f * windowSamples;
                    }
                    spawn (c, s);
                }
            }
            else
                spawnAcc = 1.0;   // il primo grano parte subito quando il gate si apre

            // ---- somma dei grani attivi ----
            float oL = 0.0f, oR = 0.0f;
            if (activeCount > 0)
            {
                for (auto& g : grains)
                {
                    if (! g.active)
                        continue;

                    const float w = windowAt (g.env, (float) g.age / (float) g.len) * g.amp;
                    const auto i0 = (int64_t) std::floor (g.pos);
                    const float fr = (float) (g.pos - (double) i0);
                    const auto a0 = (size_t) (i0 & mask), a1 = (size_t) ((i0 + 1) & mask);
                    const float sl = bL[a0] + (bL[a1] - bL[a0]) * fr;
                    const float sR = bR[a0] + (bR[a1] - bR[a0]) * fr;
                    oL += sl * w * g.gl;
                    oR += sR * w * g.gr;

                    g.pos += g.inc;
                    if (++g.age >= g.len)
                    {
                        g.active = false;
                        --activeCount;
                    }
                }
                produced = true;
            }

            outL[i] = std::tanh (oL);
            outR[i] = std::tanh (oR);
        }

        // posizioni dei grani per la grafica
        for (size_t k = 0; k < grains.size(); ++k)
            viz[k].store (grains[k].active
                              ? juce::jlimit (0.0f, 1.5f, (float) (((double) writeAbs - grains[k].pos) / windowSamples))
                              : -1.0f,
                          std::memory_order_relaxed);

        return produced;
    }

private:
    struct Grain
    {
        bool active = false;
        double pos = 0.0, inc = 1.0;   // pos = indice assoluto nell'audio registrato
        int age = 0, len = 1, env = 0;
        float amp = 1.0f, gl = 1.0f, gr = 1.0f;
    };

    static constexpr int kWin = 1024;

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

    void spawn (double centerAbs, const GranularSettings& s)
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
        const float semis = s.pitch + (rng.nextFloat() * 2.0f - 1.0f) * s.rpitch;
        double inc = std::pow (2.0, (double) semis / 12.0);
        const double absInc = inc;
        if (s.reverse)
            inc = -inc;

        int len = juce::jmax (32, (int) ((double) sizeMs * 0.001 * sampleRate));
        len = juce::jmin (len, (int) (0.5 * (double) bufLen / juce::jmax (1.0, absInc)));

        // posizione casuale: fino a +-rpos/2 della finestra di 4 secondi
        const double c = centerAbs + (double) ((rng.nextFloat() * 2.0f - 1.0f) * s.rpos * 0.5f) * windowSamples;
        double start = c - 0.5 * (double) len * inc;   // il grano e' centrato sul punto scelto

        // il grano deve leggere solo audio gia' registrato e ancora presente nel buffer
        const double span = (double) len * inc;
        const double lowSpan = std::min (0.0, span), highSpan = std::max (0.0, span);
        const double hi = (double) writeAbs - 32.0 - highSpan;
        double lo = (double) writeAbs - (double) bufLen + 32.0 - lowSpan;
        if (lo > hi)
            lo = hi;
        start = juce::jlimit (lo, hi, start);

        const float pan = (rng.nextFloat() * 2.0f - 1.0f) * s.spread;
        const float ang = (pan + 1.0f) * 0.78539816f;
        g->gl = std::cos (ang) * 1.41421356f;
        g->gr = std::sin (ang) * 1.41421356f;

        const float overlap = s.density * sizeMs * 0.001f;
        g->amp = 1.0f / std::sqrt (juce::jmax (1.0f, overlap));

        g->len = len;
        g->pos = start;
        g->inc = inc;
        g->age = 0;
        g->env = juce::jlimit (0, 3, s.env);
        g->active = true;
        ++activeCount;
    }

    double sampleRate = 44100.0, windowSamples = 176400.0;
    int bufLen = 1;
    int64_t mask = 0, writeAbs = 0;
    juce::AudioBuffer<float> buf;

    std::array<Grain, maxGrains> grains {};
    int activeCount = 0;
    std::array<std::array<float, kWin + 1>, 4> win {};

    std::array<bool, 128> held {};
    std::array<int, 16> heldList {};
    int heldCount = 0;
    unsigned rr = 0;

    double anchor = 0.0, spawnAcc = 1.0;
    int lastCell = -1;

    // grafica: forma d'onda degli ultimi secondi e posizione dei grani
    std::array<std::atomic<float>, kBins> bins {};
    std::atomic<int> binIdx { 0 };
    std::array<std::atomic<float>, maxGrains> viz {};
    float binAcc = 0.0f;
    int binCount = 0, binLen = 1;

    juce::Random rng;
};
