#pragma once
#include <vector>
#include <cmath>

// Filtro a variabile di stato (TPT). Restituisce un passa-banda normalizzato (guadagno 1 al centro).
struct Svf
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.0f;

    void setup (float freq, float q, double sampleRate)
    {
        const float g = std::tan (3.14159265f * freq / (float) sampleRate);
        k  = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    float bandpass (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v1 * k;
    }

    void reset() { ic1 = ic2 = 0.0f; }
};

// Allpass di Schroeder, usato per "sfocare" i transienti (Blur)
struct AllPass
{
    std::vector<float> buf;
    int pos = 0;
    float g = 0.6f;

    void prepare (int length)
    {
        buf.assign ((size_t) std::max (1, length), 0.0f);
        pos = 0;
    }

    float process (float x)
    {
        const float d = buf[(size_t) pos];
        const float v = x + g * d;
        const float y = -g * v + d;
        buf[(size_t) pos] = v;
        if (++pos >= (int) buf.size())
            pos = 0;
        return y;
    }
};
