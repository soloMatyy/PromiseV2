#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ids
{
    constexpr int numSteps = 16;
    constexpr int numFx = 8;

    // Ordine degli effetti: indice usato ovunque (righe della griglia, flag per step)
    enum Fx { Loop = 0, Stretch, Vari, Spread, Blur, Dist, Color, Space };

    inline const char* const fxNames[numFx]  = { "loop", "stretch", "vari", "spread", "blur", "dist", "color", "space" };
    inline const char* const fxLabels[numFx] = { "Loop", "Stretch", "Varispeed", "Spread", "Blur", "Distort", "Color", "Space" };

    inline juce::String stepId (int step, int fx)
    {
        return "s" + juce::String (step) + "_" + fxNames[fx];
    }
}

namespace ids
{
    // interruttori manuali della pagina MAIN (effetto sempre acceso)
    inline juce::String mainId (int fx) { return juce::String ("m_") + fxNames[fx]; }
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
