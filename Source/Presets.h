#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace presets
{
    // preset di fabbrica
    int count();
    juce::String name (int index);
    void apply (juce::AudioProcessor& proc, juce::AudioProcessorValueTreeState& apvts, int index);

    // preset dell'utente: file .promisepreset in una cartella dentro i dati dell'applicazione
    juce::File userFolder();
    juce::StringArray userNames();
    bool saveUser (juce::AudioProcessorValueTreeState& apvts, const juce::String& name);
    bool loadUser (juce::AudioProcessorValueTreeState& apvts, const juce::String& name);
    bool deleteUser (const juce::String& name);
}
