#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <functional>
#include <memory>
#include <vector>
#include "PluginProcessor.h"

namespace pal
{
    const juce::Colour bg      { 0xff06060a };
    const juce::Colour panel2  { 0xff0c0c13 };
    const juce::Colour btn     { 0xff1c1c29 };
    const juce::Colour line    { 0xff2b2b3d };
    const juce::Colour mute    { 0xff8b8ba3 };
    const juce::Colour accent  { 0xffa855f7 };   // viola
    const juce::Colour accent2 { 0xffd8b4fe };   // viola chiaro
}

class PromiseLnF : public juce::LookAndFeel_V4
{
public:
    PromiseLnF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isOver, bool isDown) override;
};

// Cella della griglia step x effetto
class CellButton : public juce::ToggleButton
{
public:
    bool beat = false;   // step 1, 5, 9, 13: sfondo un po' piu' chiaro
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;
};

// Pulsante effetto della pagina MAIN (LED + icona)
class FxButton : public juce::ToggleButton
{
public:
    int fx = 0;
    bool lit = false;
    juce::String label;
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;
};

// Manopola: il click destro apre la scrittura del valore a mano
class KnobSlider : public juce::Slider
{
public:
    std::function<void()> onRightClick;

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() && onRightClick)
        {
            onRightClick();
            return;
        }
        juce::Slider::mouseDown (e);
    }
};

// Contenuto grafico a dimensione fissa (580 x 456): la finestra lo scala quando viene ridimensionata
class PromiseBody : public juce::Component, private juce::Timer
{
public:
    explicit PromiseBody (PromiseProcessor&);
    ~PromiseBody() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob
    {
        KnobSlider slider;
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };

    struct Combo
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<ComboAtt> att;
    };

    void timerCallback() override;
    void showTab (int index);
    void paintDisplay (juce::Graphics&);
    void rebuildPresetList();
    void stepPreset (int delta);
    void promptSave();
    void promptDelete();
    void promptValue (juce::Slider&, const juce::String& title);
    void paintWave (juce::Graphics&, juce::Rectangle<float> area);
    void addKnob (Knob&, const juce::String& text, const juce::String& paramId, std::vector<juce::Component*>* group);
    void addCombo (Combo&, const juce::String& text, const juce::String& paramId,
                   const juce::StringArray& items, std::vector<juce::Component*>* group);

    PromiseProcessor& proc;
    PromiseLnF lnf;

    // header
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton saveBtn { "SAVE" }, delBtn { "DEL" };
    int shownProgram = -1;

    // manopole laterali
    Knob inKnob, outKnob;

    // pagina MAIN
    std::array<FxButton, ids::numFx> mainBtn;
    std::array<std::unique_ptr<ButtonAtt>, ids::numFx> mainAtt;

    // pagina TABLE
    std::array<std::array<CellButton, ids::numFx>, ids::numSteps> cells;
    std::array<std::array<std::unique_ptr<ButtonAtt>, ids::numFx>, ids::numSteps> cellAtt;

    // pagina FX
    Combo stepDiv, loopDiv;
    Knob stretchRate, variDepth, variTime, spread, blur, dist, distLevel, colorFreq, colorAmt, spaceAmt, spaceSize, mix;

    // pagina GRANULAR
    juce::TextButton gOnBtn { "ON" }, gRevBtn { "REVERSE" }, gFrzBtn { "FREEZE" }, gHoldBtn { "HOLD" }, gLoadBtn { "LOAD" };
    std::unique_ptr<ButtonAtt> gOnAtt, gRevAtt, gFrzAtt, gHoldAtt;
    Combo gMode, gEnv, gSteps, gDiv;
    Knob gSize, gPos, gDensity, gPitch, gRPos, gRPitch, gRSize, gSpread, gMix;
    std::array<CellButton, 64> gCells;
    std::array<std::unique_ptr<ButtonAtt>, 64> gCellAtt;
    juce::Label gName;
    juce::String shownSampleName;
    std::unique_ptr<juce::FileChooser> chooser;

    std::array<juce::TextButton, 4> tabBtn;
    std::vector<juce::Component*> mainGroup, tableGroup, fxGroup, granGroup;

    int tab = 0;
    int shownStep = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PromiseBody)
};

constexpr int kBodyW = 580, kBodyH = 456;

// Finestra del plugin: ridimensionabile (con maniglia d'angolo o dal bordo della finestra della DAW),
// mantiene le proporzioni e ricorda l'ultima dimensione usata.
class PromiseEditor : public juce::AudioProcessorEditor
{
public:
    explicit PromiseEditor (PromiseProcessor&);
    void resized() override;

private:
    PromiseProcessor& proc;
    PromiseBody body;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PromiseEditor)
};
