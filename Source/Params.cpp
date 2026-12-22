#include "Params.h"

using namespace juce;

namespace
{
    // Testo mostrato (e accettato quando scrivi un numero) per i parametri
    AudioParameterFloatAttributes attrs (const String& suffix, float scale, int decimals)
    {
        return AudioParameterFloatAttributes()
            .withStringFromValueFunction ([suffix, scale, decimals] (float v, int)
            {
                return String (v * scale, decimals) + suffix;
            })
            .withValueFromStringFunction ([scale] (const String& t)
            {
                return t.retainCharacters ("0123456789.-").getFloatValue() / scale;
            });
    }

    AudioParameterFloatAttributes pctAttr()   { return attrs (" %", 100.0f, 0); }
    AudioParameterFloatAttributes dbAttr()    { return attrs (" dB", 1.0f, 1); }
    AudioParameterFloatAttributes hzAttr()    { return attrs (" Hz", 1.0f, 0); }
    AudioParameterFloatAttributes stepsAttr() { return attrs (" step", 1.0f, 0); }
}

AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pid = [] (const String& s) { return ParameterID { s, 1 }; };

    // --- 16 step x 8 effetti: interruttori on/off ---
    for (int s = 0; s < ids::numSteps; ++s)
        for (int f = 0; f < ids::numFx; ++f)
            layout.add (std::make_unique<AudioParameterBool> (
                pid (ids::stepId (s, f)),
                "Step " + String (s + 1) + " " + ids::fxLabels[f],
                false));

    // --- Pagina MAIN: effetti sempre accesi (in OR con il sequencer) ---
    for (int f = 0; f < ids::numFx; ++f)
        layout.add (std::make_unique<AudioParameterBool> (
            pid (ids::mainId (f)), String ("Main ") + ids::fxLabels[f], false));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("in_gain"), "Input Gain", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("dist_level"), "Distort Level", NormalisableRange<float> (-18.0f, 6.0f, 0.1f), 0.0f, dbAttr()));

    // --- Globali ---
    layout.add (std::make_unique<AudioParameterChoice> (
        pid ("step_div"), "Step Length", StringArray { "1/8", "1/16", "1/32" }, 1));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("mix"), "Mix", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("gain"), "Output Gain", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr()));

    // --- Parametri degli 8 effetti ---
    layout.add (std::make_unique<AudioParameterChoice> (
        pid ("loop_div"), "Loop Length", StringArray { "1/2 step", "1/4 step", "1/8 step", "1/16 step" }, 1));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("stretch_rate"), "Stretch Rate", NormalisableRange<float> (0.25f, 1.0f, 0.001f), 0.5f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("vari_depth"), "Varispeed Depth", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("vari_time"), "Varispeed Time (steps)", NormalisableRange<float> (1.0f, 8.0f, 1.0f), 4.0f, stepsAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("spread_amt"), "Spread", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("blur_amt"), "Blur", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("dist_drive"), "Distort Drive", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("color_freq"), "Color Frequency", NormalisableRange<float> (200.0f, 8000.0f, 1.0f, 0.3f), 1200.0f, hzAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("color_amt"), "Color Amount", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.85f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("space_amt"), "Space Level", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f, pctAttr()));

    layout.add (std::make_unique<AudioParameterFloat> (
        pid ("space_size"), "Space Size", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f, pctAttr()));

    // --- Modulo GRANULAR (tutti con prefisso "g_", automatizzabili) ---
    layout.add (std::make_unique<AudioParameterBool> (pid ("g_on"), "Granular On", false));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("g_mode"), "Granular Mode", StringArray { "Hold", "Step", "Keys" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_size"), "Grain Size",
        NormalisableRange<float> (5.0f, 500.0f, 1.0f, 0.4f), 120.0f, attrs (" ms", 1.0f, 0)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_pos"), "Grain Position",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, pctAttr()));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_density"), "Grain Density",
        NormalisableRange<float> (1.0f, 100.0f, 0.1f, 0.5f), 20.0f, attrs (" /s", 1.0f, 0)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_pitch"), "Grain Pitch",
        NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, attrs (" st", 1.0f, 2)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_rpos"), "Random Position",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.1f, pctAttr()));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_rpitch"), "Random Pitch",
        NormalisableRange<float> (0.0f, 12.0f, 0.01f), 0.0f, attrs (" st", 1.0f, 2)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_rsize"), "Random Size",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.1f, pctAttr()));
    layout.add (std::make_unique<AudioParameterBool> (pid ("g_reverse"), "Grain Reverse", false));
    layout.add (std::make_unique<AudioParameterBool> (pid ("g_freeze"), "Grain Freeze", false));
    layout.add (std::make_unique<AudioParameterBool> (pid ("g_hold"), "Granular Hold", false));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_spread"), "Stereo Spread",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f, pctAttr()));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("g_env"), "Grain Envelope",
        StringArray { "Hann", "Triangle", "Trapezoid", "Gauss" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("g_mix"), "Granular Mix",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttr()));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("g_steps"), "Granular Steps",
        StringArray { "4", "8", "12", "16", "24", "32", "48", "64" }, 3));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("g_div"), "Granular Step Length",
        StringArray { "1/4", "1/8", "1/16", "1/32" }, 2));
    for (int c = 0; c < 64; ++c)
        layout.add (std::make_unique<AudioParameterBool> (
            pid ("g_c" + String (c)), "Granular Cell " + String (c + 1), false));

    return layout;
}
