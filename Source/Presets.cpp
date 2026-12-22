#include "Presets.h"
#include "Params.h"
#include <array>
#include <vector>

namespace
{
    // bit per effetto: indice = ids::Fx
    constexpr int L = 1, S = 2, V = 4, P = 8, B = 16, D = 32, C = 64, X = 128;

    struct Pat
    {
        std::array<uint8_t, 16> a {};
        Pat& set (std::initializer_list<int> idx, int m) { for (int i : idx) a[(size_t) i] |= (uint8_t) m; return *this; }
        Pat& range (int from, int to, int m)             { for (int i = from; i <= to; ++i) a[(size_t) i] |= (uint8_t) m; return *this; }
        Pat& every (int first, int stride, int m)        { for (int i = first; i < 16; i += stride) a[(size_t) i] |= (uint8_t) m; return *this; }
    };

    struct Def
    {
        const char* name;
        std::array<uint8_t, 16> steps;
        std::vector<std::pair<const char*, float>> params;
    };

    const std::vector<Def>& defs()
    {
        static const std::vector<Def> d =
        {
            { "INIT", Pat().a, {} },

            // Trap / dark: tape stop sugli ultimi 4 step (Varispeed + Distort)
            { "Dark Trap - Tape Stop", Pat().range (12, 15, V | D).a,
              { { "vari_depth", 1.0f }, { "vari_time", 4.0f }, { "dist_drive", 0.45f }, { "dist_level", 0.0f }, { "mix", 0.9f } } },

            // Lo-fi hip hop: half-time granulare (Stretch + Blur + Space)
            { "Lo-Fi Hop - Half Time", Pat().range (4, 7, S | B | X).range (12, 15, S | B | X).a,
              { { "stretch_rate", 0.5f }, { "blur_amt", 0.8f }, { "space_amt", 0.55f }, { "space_size", 0.8f }, { "mix", 0.85f } } },

            // Trap / EDM: stutter (Loop) con Spread sui colpi
            { "Trap / EDM - Stutter", Pat().set ({ 3, 7, 11, 14, 15 }, L | P).a,
              { { "loop_div", 1.0f }, { "spread_amt", 0.9f }, { "mix", 1.0f } } },

            // Boom bap: accenti lo-fi (Color + Space) sui controtempi
            { "Boom Bap - Radio Lo-Fi", Pat().every (2, 4, C | X).a,
              { { "color_freq", 1500.0f }, { "color_amt", 1.0f }, { "space_amt", 0.3f }, { "mix", 0.8f } } },

            // Ambient / cinematic: nuvola continua
            { "Ambient - Cloud", Pat().every (0, 2, S | B | X).every (1, 2, B | X).a,
              { { "stretch_rate", 0.5f }, { "blur_amt", 1.0f }, { "space_amt", 0.7f }, { "space_size", 0.9f }, { "mix", 0.6f } } },

            // Industrial / dark techno: crush ritmico
            { "Industrial - Crush", Pat().every (1, 4, D | C).set ({ 3, 11 }, L | D).set ({ 7, 15 }, V | D).a,
              { { "dist_drive", 0.8f }, { "dist_level", -4.0f }, { "color_freq", 900.0f }, { "vari_time", 2.0f }, { "mix", 0.85f } } }
        };
        return d;
    }
}

int presets::count() { return (int) defs().size(); }

juce::String presets::name (int index)
{
    return defs()[(size_t) juce::jlimit (0, count() - 1, index)].name;
}

void presets::apply (juce::AudioProcessor& proc, juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& d = defs()[(size_t) juce::jlimit (0, count() - 1, index)];

    // riporta tutto ai valori di default, tranne i livelli di ingresso/uscita
    for (auto* p : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto id = r->getParameterID();
            if (id == "gain" || id == "in_gain" || id.startsWith ("g_"))
                continue;
            r->setValueNotifyingHost (r->getDefaultValue());
        }

    for (int s = 0; s < ids::numSteps; ++s)
        for (int f = 0; f < ids::numFx; ++f)
            if (d.steps[(size_t) s] & (1 << f))
                if (auto* p = apvts.getParameter (ids::stepId (s, f)))
                    p->setValueNotifyingHost (1.0f);

    for (const auto& kv : d.params)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
}

// ---------------------------------------------------------------- preset dell'utente

namespace
{
    juce::File userFileFor (const juce::String& name)
    {
        return presets::userFolder().getChildFile (juce::File::createLegalFileName (name.trim()) + ".promisepreset");
    }
}

juce::File presets::userFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("ymMatyy").getChildFile ("Promise").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

juce::StringArray presets::userNames()
{
    juce::StringArray names;
    for (const auto& f : userFolder().findChildFiles (juce::File::findFiles, false, "*.promisepreset"))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

bool presets::saveUser (juce::AudioProcessorValueTreeState& apvts, const juce::String& name)
{
    if (name.trim().isEmpty())
        return false;

    auto state = apvts.copyState();
    state.removeProperty ("uiWidth", nullptr);       // dimensione della finestra e nome del preset
    state.removeProperty ("presetLabel", nullptr);   // non fanno parte del suono

    if (auto xml = state.createXml())
        return userFileFor (name).replaceWithText (xml->toString());
    return false;
}

bool presets::loadUser (juce::AudioProcessorValueTreeState& apvts, const juce::String& name)
{
    const auto file = userFileFor (name);
    if (! file.existsAsFile())
        return false;

    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    const auto width = apvts.state.getProperty ("uiWidth");
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    if (! width.isVoid())
        apvts.state.setProperty ("uiWidth", width, nullptr);
    return true;
}

bool presets::deleteUser (const juce::String& name)
{
    return userFileFor (name).deleteFile();
}
