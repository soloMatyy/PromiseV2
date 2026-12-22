#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    constexpr int W = 580, H = 456;
    constexpr int kUserBase = 1000;   // id dei preset utente nel menu
    constexpr int kTabsY = 408;
    const juce::Rectangle<int> kDisplay { 102, 62, 376, 132 };
    const juce::Rectangle<int> kContent { 14, 206, 552, 196 };

    // griglia TABLE
    constexpr int kLabelW = 58, kCellW = 30, kCellH = 22;
    const int kGridX = kContent.getX() + kLabelW;
    const int kGridY = kContent.getY() + 18;

    juce::Font mono (float h)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain));
    }

    juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

    // Stella del logo: 8 raggi affusolati sfumati dal bianco al viola, alone e nucleo luminoso
    void drawStar (juce::Graphics& g, juce::Point<float> c, float r)
    {
        g.setGradientFill (juce::ColourGradient (pal::accent.withAlpha (0.55f), c.x, c.y,
                                                 pal::accent.withAlpha (0.0f), c.x + r * 1.7f, c.y, true));
        g.fillEllipse (c.x - r * 1.7f, c.y - r * 1.7f, r * 3.4f, r * 3.4f);

        for (int i = 0; i < 8; ++i)
        {
            const bool major = (i % 2 == 0);
            const float ang = juce::MathConstants<float>::pi * 0.25f * (float) i;
            const float len = major ? r : r * 0.66f;
            const float w   = major ? r * 0.17f : r * 0.12f;

            juce::Path p;
            p.startNewSubPath (0.0f, -len);
            p.quadraticTo (w * 0.35f, -len * 0.25f, w, 0.0f);
            p.lineTo (-w, 0.0f);
            p.quadraticTo (-w * 0.35f, -len * 0.25f, 0.0f, -len);
            p.closeSubPath();

            const auto tf = juce::AffineTransform::rotation (ang).translated (c.x, c.y);
            const juce::Point<float> tip (c.x + std::sin (ang) * len, c.y - std::cos (ang) * len);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, tip.x, tip.y,
                                                     pal::accent, c.x, c.y, false));
            g.fillPath (p, tf);
        }

        g.setColour (pal::accent.withAlpha (0.9f));
        g.drawEllipse (c.x - r * 0.3f, c.y - r * 0.3f, r * 0.6f, r * 0.6f, 1.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (c.x - r * 0.15f, c.y - r * 0.15f, r * 0.3f, r * 0.3f);
    }

    // Icone vettoriali degli 8 effetti
    void drawIcon (juce::Graphics& g, int fx, juce::Rectangle<float> a, juce::Colour col)
    {
        g.setColour (col);
        const float cx = a.getCentreX(), cy = a.getCentreY(), r = a.getWidth() * 0.5f;
        const juce::PathStrokeType st (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path p;

        switch (fx)
        {
            case 0:   // loop
            {
                const float rr = r * 0.8f;
                p.addCentredArc (cx, cy, rr, rr, 0.0f, 0.7f, 5.8f, true);
                g.strokePath (p, st);
                const float hx = cx + rr * std::sin (0.7f), hy = cy - rr * std::cos (0.7f);
                juce::Path head;
                head.addTriangle (hx - 3.5f, hy - 2.0f, hx + 3.5f, hy - 2.5f, hx + 0.5f, hy + 4.0f);
                g.fillPath (head);
                break;
            }
            case 1:   // stretch
                p.startNewSubPath (cx - r, cy); p.lineTo (cx + r, cy);
                p.startNewSubPath (cx - r + 4.0f, cy - 4.0f); p.lineTo (cx - r, cy); p.lineTo (cx - r + 4.0f, cy + 4.0f);
                p.startNewSubPath (cx + r - 4.0f, cy - 4.0f); p.lineTo (cx + r, cy); p.lineTo (cx + r - 4.0f, cy + 4.0f);
                g.strokePath (p, st);
                break;
            case 2:   // varispeed
                p.startNewSubPath (cx - r, cy - r * 0.6f); p.lineTo (cx + r, cy + r * 0.6f);
                p.startNewSubPath (cx + r - 5.0f, cy + r * 0.6f + 1.0f); p.lineTo (cx + r, cy + r * 0.6f); p.lineTo (cx + r - 1.0f, cy + r * 0.6f - 5.0f);
                g.strokePath (p, st);
                break;
            case 3:   // spread
                for (int k = -1; k <= 1; ++k)
                {
                    p.startNewSubPath (cx, cy + r);
                    p.lineTo (cx + (float) k * r, cy - r);
                }
                g.strokePath (p, st);
                break;
            case 4:   // blur
                g.setColour (col);                    g.drawEllipse (cx - r * 0.35f, cy - r * 0.35f, r * 0.7f, r * 0.7f, 1.6f);
                g.setColour (col.withAlpha (0.6f));   g.drawEllipse (cx - r * 0.7f,  cy - r * 0.7f,  r * 1.4f, r * 1.4f, 1.4f);
                g.setColour (col.withAlpha (0.3f));   g.drawEllipse (cx - r,         cy - r,         r * 2.0f, r * 2.0f, 1.2f);
                break;
            case 5:   // distort
                p.startNewSubPath (cx - r, cy);
                p.lineTo (cx - r * 0.5f, cy - r);
                p.lineTo (cx, cy + r);
                p.lineTo (cx + r * 0.5f, cy - r);
                p.lineTo (cx + r, cy);
                g.strokePath (p, st);
                break;
            case 6:   // color
                g.drawEllipse (cx - r, cy - r * 0.6f, r * 1.3f, r * 1.3f, 1.6f);
                g.drawEllipse (cx - r * 0.3f, cy - r * 0.6f, r * 1.3f, r * 1.3f, 1.6f);
                break;
            case 7:   // space
            {
                const float dx = r * 0.7f;
                const float pts[6][2] = { { 0.0f, -1.0f }, { -0.5f, 0.0f }, { 0.5f, 0.0f }, { -1.0f, 1.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f } };
                for (auto& q : pts)
                    g.fillEllipse (cx + q[0] * dx - 1.7f, cy + q[1] * r * 0.8f - 1.7f, 3.4f, 3.4f);
                break;
            }
            default: break;
        }
    }
}

// ---------------------------------------------------------------- Look & Feel

PromiseLnF::PromiseLnF()
{
    setColour (juce::ResizableWindow::backgroundColourId, pal::bg);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0a0a10));
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::outlineColourId, pal::line);
    setColour (juce::ComboBox::arrowColourId, pal::accent);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff12121b));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pal::accent.darker (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::Label::textColourId, pal::mute);
    setColour (juce::TextButton::textColourOffId, pal::mute);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff12121b));
}

void PromiseLnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float ang = startAngle + pos * (endAngle - startAngle);
    const float tr = r - 2.0f;
    const juce::PathStrokeType thin (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType wide (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc (c.x, c.y, tr, tr, 0.0f, startAngle, endAngle, true);
    g.setColour (pal::line);
    g.strokePath (track, thin);

    juce::Path val;
    val.addCentredArc (c.x, c.y, tr, tr, 0.0f, startAngle, ang, true);
    g.setColour (pal::accent.withAlpha (0.25f));
    g.strokePath (val, wide);
    g.setColour (pal::accent);
    g.strokePath (val, thin);

    // corpo con riflesso
    const float br = r - 10.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff45455f), c.x - br * 0.5f, c.y - br * 0.7f,
                                             juce::Colour (0xff0f0f17), c.x + br * 0.5f, c.y + br * 0.9f, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.3f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawEllipse (c.x - br + 2.0f, c.y - br + 2.0f, (br - 2.0f) * 2.0f, (br - 2.0f) * 2.0f, 1.0f);

    // indicatore
    juce::Path ind;
    ind.addRoundedRectangle (-1.6f, -br + 3.5f, 3.2f, br * 0.45f, 1.6f);
    g.setColour (juce::Colours::white);
    g.fillPath (ind, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void PromiseLnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                       bool isOver, bool isDown)
{
    auto r = b.getLocalBounds().toFloat();

    if (b.getName() == "tab")
    {
        if (b.getToggleState())
        {
            g.setGradientFill (juce::ColourGradient (pal::accent.withAlpha (0.0f), r.getX(), r.getY(),
                                                     pal::accent.withAlpha (0.25f), r.getX(), r.getBottom(), false));
            g.fillRect (r);
            g.setColour (pal::accent);
            g.fillRect (r.removeFromBottom (2.0f));
        }
        else if (isOver)
        {
            g.setColour (juce::Colours::white.withAlpha (0.04f));
            g.fillRect (r);
        }
        return;
    }

    r = r.reduced (1.0f);
    const bool on = b.getToggleState();
    g.setGradientFill (juce::ColourGradient ((on ? pal::accent.darker (0.5f) : pal::btn).brighter (0.15f), r.getX(), r.getY(),
                                             (on ? pal::accent.darker (0.8f) : pal::btn).darker (0.2f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 9.0f);
    g.setColour (on || isOver || isDown ? pal::accent : pal::line);
    g.drawRoundedRectangle (r, 9.0f, 1.1f);
}

// ---------------------------------------------------------------- pulsanti

void CellButton::paintButton (juce::Graphics& g, bool isOver, bool)
{
    auto b = getLocalBounds().toFloat().reduced (1.5f);

    if (getToggleState())
    {
        g.setColour (pal::accent.withAlpha (0.28f));
        g.fillRoundedRectangle (b.expanded (1.5f), 6.0f);
        g.setGradientFill (juce::ColourGradient (pal::accent2, b.getX(), b.getY(),
                                                 pal::accent.darker (0.2f), b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, 4.0f);
    }
    else
    {
        g.setColour (beat ? pal::btn.brighter (0.1f) : pal::btn);
        g.fillRoundedRectangle (b, 4.0f);
    }

    if (isOver)
    {
        g.setColour (juce::Colours::white.withAlpha (0.1f));
        g.fillRoundedRectangle (b, 4.0f);
    }
}

void FxButton::paintButton (juce::Graphics& g, bool isOver, bool)
{
    auto b = getLocalBounds().toFloat().reduced (2.0f);
    const bool on = getToggleState();

    g.setGradientFill (juce::ColourGradient (pal::btn.brighter (0.15f), b.getX(), b.getY(),
                                             pal::btn.darker (0.3f), b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 12.0f);

    if (lit)
    {
        g.setGradientFill (juce::ColourGradient (pal::accent.withAlpha (0.28f), b.getRight(), b.getY(),
                                                 pal::accent.withAlpha (0.0f), b.getCentreX(), b.getCentreY(), true));
        g.fillRoundedRectangle (b, 12.0f);
    }

    if (on)
    {
        g.setColour (pal::accent.withAlpha (0.25f));
        g.drawRoundedRectangle (b.expanded (1.5f), 13.0f, 3.0f);
    }
    g.setColour (on ? pal::accent : pal::line);
    g.drawRoundedRectangle (b, 12.0f, 1.2f);

    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawLine (b.getX() + 12.0f, b.getY() + 1.5f, b.getRight() - 12.0f, b.getY() + 1.5f);

    g.setColour (juce::Colours::white);
    g.setFont (bold (11.5f));
    g.drawText (label, b.reduced (12.0f, 10.0f), juce::Justification::topLeft);

    // LED
    const auto led = juce::Rectangle<float> (b.getRight() - 20.0f, b.getY() + 10.0f, 9.0f, 9.0f);
    if (lit)
    {
        g.setGradientFill (juce::ColourGradient (pal::accent.withAlpha (0.6f), led.getCentreX(), led.getCentreY(),
                                                 pal::accent.withAlpha (0.0f), led.getCentreX() + 12.0f, led.getCentreY(), true));
        g.fillEllipse (led.expanded (12.0f));
    }
    g.setColour (lit ? pal::accent2 : juce::Colour (0xff383849));
    g.fillEllipse (led);

    drawIcon (g, fx, juce::Rectangle<float> (b.getRight() - 36.0f, b.getBottom() - 32.0f, 22.0f, 22.0f),
              lit ? pal::accent2 : pal::mute);

    if (isOver)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (b, 12.0f);
    }
}

// ---------------------------------------------------------------- editor

PromiseBody::PromiseBody (PromiseProcessor& p)
    : proc (p)
{
    setLookAndFeel (&lnf);

    // header: preset (di fabbrica + i tuoi)
    addAndMakeVisible (presetBox);
    rebuildPresetList();

    const auto savedLabel = proc.apvts.state.getProperty ("presetLabel").toString();
    if (savedLabel.isNotEmpty())
        presetBox.setText (savedLabel, juce::dontSendNotification);
    else
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    shownProgram = proc.getCurrentProgram();
    delBtn.setEnabled (presetBox.getSelectedId() >= kUserBase);

    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= kUserBase)
            presets::loadUser (proc.apvts, presetBox.getText());
        else if (id > 0)
        {
            proc.setCurrentProgram (id - 1);
            shownProgram = id - 1;
        }
        proc.apvts.state.setProperty ("presetLabel", presetBox.getText(), nullptr);
        delBtn.setEnabled (id >= kUserBase);
    };

    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { promptSave(); };
    delBtn.onClick  = [this] { promptDelete(); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);
    addAndMakeVisible (saveBtn);
    addAndMakeVisible (delBtn);

    // manopole laterali
    addKnob (inKnob,  "INPUT",  "in_gain", nullptr);
    addKnob (outKnob, "OUTPUT", "gain",    nullptr);

    // pagina MAIN
    for (int f = 0; f < ids::numFx; ++f)
    {
        auto& b = mainBtn[(size_t) f];
        b.fx = f;
        b.label = juce::String (ids::fxLabels[f]).toUpperCase();
        addChildComponent (b);
        mainGroup.push_back (&b);
        mainAtt[(size_t) f] = std::make_unique<ButtonAtt> (proc.apvts, ids::mainId (f), b);
    }

    // pagina TABLE
    for (int s = 0; s < ids::numSteps; ++s)
        for (int f = 0; f < ids::numFx; ++f)
        {
            auto& c = cells[(size_t) s][(size_t) f];
            c.beat = (s % 4 == 0);
            addChildComponent (c);
            tableGroup.push_back (&c);
            cellAtt[(size_t) s][(size_t) f] = std::make_unique<ButtonAtt> (proc.apvts, ids::stepId (s, f), c);
        }

    // pagina FX
    addCombo (stepDiv, "STEP",        "step_div", { "1/8", "1/16", "1/32" }, &fxGroup);
    addCombo (loopDiv, "LOOP LENGTH", "loop_div", { "1/2 step", "1/4 step", "1/8 step", "1/16 step" }, &fxGroup);

    addKnob (stretchRate, "STRETCH",    "stretch_rate", &fxGroup);
    addKnob (variDepth,   "VARI DEPTH", "vari_depth",   &fxGroup);
    addKnob (variTime,    "VARI STEPS", "vari_time",    &fxGroup);
    addKnob (spread,      "SPREAD",     "spread_amt",   &fxGroup);
    addKnob (blur,        "BLUR",       "blur_amt",     &fxGroup);
    addKnob (dist,        "DRIVE",      "dist_drive",   &fxGroup);
    addKnob (distLevel,   "DIST LEVEL", "dist_level",   &fxGroup);
    addKnob (colorFreq,   "COLOR FREQ", "color_freq",   &fxGroup);
    addKnob (colorAmt,    "COLOR AMT",  "color_amt",    &fxGroup);
    addKnob (spaceAmt,    "SPACE LVL",  "space_amt",    &fxGroup);
    addKnob (spaceSize,   "SPACE SIZE", "space_size",   &fxGroup);
    addKnob (mix,         "MIX",        "mix",          &fxGroup);

    // pagina GRANULAR
    auto addToggle = [this] (juce::TextButton& b, const juce::String& id, std::unique_ptr<ButtonAtt>& att)
    {
        b.setClickingTogglesState (true);
        addChildComponent (b);
        granGroup.push_back (&b);
        att = std::make_unique<ButtonAtt> (proc.apvts, id, b);
    };
    addToggle (gOnBtn,   "g_on",      gOnAtt);
    addToggle (gRevBtn,  "g_reverse", gRevAtt);
    addToggle (gFrzBtn,  "g_freeze",  gFrzAtt);
    addToggle (gHoldBtn, "g_hold",    gHoldAtt);

    addCombo (gMode,  "MODE",  "g_mode",  { "Hold", "Step", "Keys" }, &granGroup);
    addCombo (gEnv,   "ENV",   "g_env",   { "Hann", "Triangle", "Trapezoid", "Gauss" }, &granGroup);
    addCombo (gSteps, "STEPS", "g_steps", { "4", "8", "12", "16", "24", "32", "48", "64" }, &granGroup);
    addCombo (gDiv,   "DIV",   "g_div",   { "1/4", "1/8", "1/16", "1/32" }, &granGroup);

    addKnob (gSize,    "SIZE",    "g_size",    &granGroup);
    addKnob (gPos,     "POS",     "g_pos",     &granGroup);
    addKnob (gDensity, "DENSITY", "g_density", &granGroup);
    addKnob (gPitch,   "PITCH",   "g_pitch",   &granGroup);
    addKnob (gRPos,    "R.POS",   "g_rpos",    &granGroup);
    addKnob (gRPitch,  "R.PITCH", "g_rpitch",  &granGroup);
    addKnob (gRSize,   "R.SIZE",  "g_rsize",   &granGroup);
    addKnob (gSpread,  "SPREAD",  "g_spread",  &granGroup);
    addKnob (gMix,     "MIX",     "g_mix",     &granGroup);

    for (int c = 0; c < 64; ++c)
    {
        auto& cell = gCells[(size_t) c];
        cell.beat = (c % 4 == 0);
        addChildComponent (cell);
        granGroup.push_back (&cell);
        gCellAtt[(size_t) c] = std::make_unique<ButtonAtt> (proc.apvts, "g_c" + juce::String (c), cell);
    }

    gName.setText ("nessun sample", juce::dontSendNotification);
    gName.setFont (mono (10.0f));
    addChildComponent (gName);
    granGroup.push_back (&gName);

    gLoadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Scegli un sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg");
        juce::Component::SafePointer<PromiseBody> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (safe != nullptr && f.existsAsFile())
                                  {
                                      safe->proc.loadSample (f);
                                      safe->repaint();
                                  }
                              });
    };
    addChildComponent (gLoadBtn);
    granGroup.push_back (&gLoadBtn);

    // tab
    static const char* tabNames[4] = { "MAIN", "TABLE", "FX", "GRANULAR" };
    for (int i = 0; i < 4; ++i)
    {
        auto& t = tabBtn[(size_t) i];
        t.setName ("tab");
        t.setButtonText (tabNames[i]);
        t.setClickingTogglesState (true);
        t.setRadioGroupId (101);
        t.onClick = [this, i] { showTab (i); };
        addAndMakeVisible (t);
    }
    tabBtn[0].setToggleState (true, juce::dontSendNotification);

    setSize (W, H);
    showTab (0);
    startTimerHz (30);
}

PromiseBody::~PromiseBody()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PromiseBody::addKnob (Knob& k, const juce::String& text, const juce::String& paramId,
                            std::vector<juce::Component*>* group)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.slider.setPopupDisplayEnabled (true, true, this);
    k.slider.onRightClick = [this, &k, text] { promptValue (k.slider, text); };

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (bold (10.0f));

    if (group != nullptr)
    {
        addChildComponent (k.slider);
        addChildComponent (k.label);
        group->push_back (&k.slider);
        group->push_back (&k.label);
    }
    else
    {
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
    }

    k.att = std::make_unique<SliderAtt> (proc.apvts, paramId, k.slider);
}

void PromiseBody::addCombo (Combo& c, const juce::String& text, const juce::String& paramId,
                             const juce::StringArray& items, std::vector<juce::Component*>* group)
{
    c.box.addItemList (items, 1);
    c.label.setText (text, juce::dontSendNotification);
    c.label.setJustificationType (juce::Justification::centredRight);
    c.label.setFont (bold (10.0f));

    addChildComponent (c.box);
    addChildComponent (c.label);
    if (group != nullptr)
    {
        group->push_back (&c.box);
        group->push_back (&c.label);
    }

    c.att = std::make_unique<ComboAtt> (proc.apvts, paramId, c.box);
}

void PromiseBody::showTab (int index)
{
    tab = index;
    for (auto* c : mainGroup)  c->setVisible (index == 0);
    for (auto* c : tableGroup) c->setVisible (index == 1);
    for (auto* c : fxGroup)    c->setVisible (index == 2);
    for (auto* c : granGroup)  c->setVisible (index == 3);
    repaint();
}

void PromiseBody::timerCallback()
{
    const int s = proc.currentStep.load();
    const unsigned mask = proc.activeMask.load();

    for (int f = 0; f < ids::numFx; ++f)
    {
        const bool lit = ((mask >> f) & 1u) != 0;
        if (mainBtn[(size_t) f].lit != lit)
        {
            mainBtn[(size_t) f].lit = lit;
            mainBtn[(size_t) f].repaint();
        }
    }

    const int program = proc.getCurrentProgram();
    if (program != shownProgram)   // cambio di programma arrivato dalla DAW
    {
        shownProgram = program;
        presetBox.setSelectedId (program + 1, juce::dontSendNotification);
        delBtn.setEnabled (false);
    }

    shownStep = s;

    const auto sampleNow = proc.getSampleName();
    if (sampleNow != shownSampleName)
    {
        shownSampleName = sampleNow;
        gName.setText (sampleNow.isEmpty() ? juce::String ("nessun sample") : sampleNow, juce::dontSendNotification);
        repaint (kDisplay);
    }
    repaint (kDisplay.expanded (2));
    if (tab == 1)
        repaint (kContent);
}

void PromiseBody::paintDisplay (juce::Graphics& g)
{
    const auto d = kDisplay.toFloat();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff040407), d.getX(), d.getY(),
                                             juce::Colour (0xff0b0b15), d.getX(), d.getBottom(), false));
    g.fillRoundedRectangle (d, 12.0f);

    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (d, 12.0f);
        g.reduceClipRegion (clip);
        g.setColour (juce::Colours::white.withAlpha (0.025f));
        for (float y = d.getY(); y < d.getBottom(); y += 3.0f)
            g.fillRect (d.getX(), y, d.getWidth(), 1.0f);
        g.setGradientFill (juce::ColourGradient (pal::accent.withAlpha (0.16f), d.getCentreX(), d.getBottom(),
                                                 pal::accent.withAlpha (0.0f), d.getCentreX(), d.getY(), false));
        g.fillRect (d);
    }

    g.setColour (pal::line);
    g.drawRoundedRectangle (d, 12.0f, 1.0f);
    g.setColour (pal::accent.withAlpha (0.18f));
    g.drawRoundedRectangle (d.reduced (1.5f), 11.0f, 1.0f);

    auto in = kDisplay.reduced (14, 10);

    g.setFont (mono (11.0f));
    g.setColour (juce::Colours::white);
    g.drawText ("_GNRT_PRCS: " + presetBox.getText().toUpperCase(),
                in.removeFromTop (16), juce::Justification::centredLeft);
    g.setColour (pal::accent2);
    g.drawText ("PROCESSING... ###", in.removeFromTop (16), juce::Justification::centredLeft);

    // barre degli step
    auto bars = in.removeFromTop (36).reduced (0, 4).toFloat();
    if (tab == 3)
        paintWave (g, bars);

    const float bw = bars.getWidth() / 16.0f;
    for (int s = 0; s < (tab == 3 ? 0 : ids::numSteps); ++s)
    {
        const auto r = juce::Rectangle<float> (bars.getX() + (float) s * bw + 2.0f, bars.getY(), bw - 4.0f, bars.getHeight());
        if (s == shownStep)
        {
            g.setColour (pal::accent.withAlpha (0.35f));
            g.fillRoundedRectangle (r.expanded (2.0f), 4.0f);
            g.setGradientFill (juce::ColourGradient (pal::accent2, r.getX(), r.getY(), pal::accent, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 3.0f);
        }
        else
        {
            g.setColour (pal::accent.withAlpha ((s % 4 == 0) ? 0.22f : 0.12f));
            g.fillRoundedRectangle (r, 3.0f);
        }
    }

    // riga di stato
    auto bottom = in.removeFromBottom (14);
    const float speed = proc.speedNow.load();
    const float pitch = 12.0f * std::log2 (std::max (speed, 0.01f));
    const bool vari = (proc.activeMask.load() & (1u << ids::Vari)) != 0;
    const auto loopTxt = proc.apvts.getParameter ("loop_div")->getCurrentValueAsText();

    g.setFont (mono (9.5f));
    g.setColour (pal::mute);
    g.drawText ("LOOP " + loopTxt + " | SPD x" + juce::String (speed, 2)
                + " | PITCH " + (pitch >= 0.0f ? "+" : "") + juce::String (pitch, 2)
                + " | VARI " + (vari ? "ON" : "OFF"),
                bottom, juce::Justification::centredLeft);
    g.drawText ("STEP " + juce::String (std::max (shownStep, 0) + 1).paddedLeft ('0', 2) + "/16",
                bottom, juce::Justification::centredRight);
}

void PromiseBody::paint (juce::Graphics& g)
{
    g.fillAll (pal::bg);

    const auto panel = getLocalBounds().toFloat().reduced (4.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1a28), panel.getX(), panel.getY(),
                                             pal::panel2, panel.getX(), panel.getBottom(), false));
    g.fillRoundedRectangle (panel, 18.0f);

    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (panel, 18.0f);
        g.reduceClipRegion (clip);
        g.setGradientFill (juce::ColourGradient (pal::accent.withAlpha (0.2f), 40.0f, 28.0f,
                                                 pal::accent.withAlpha (0.0f), 360.0f, 220.0f, true));
        g.fillRect (panel);
    }

    g.setColour (pal::line);
    g.drawRoundedRectangle (panel, 18.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (panel.reduced (1.0f), 17.0f, 1.0f);

    drawStar (g, { 34.0f, 30.0f }, 16.0f);
    g.setColour (juce::Colours::white);
    g.setFont (bold (24.0f));
    g.drawText ("Promise", 58, 12, 110, 36, juce::Justification::centredLeft);

    paintDisplay (g);

    g.setColour (pal::mute.withAlpha (0.8f));
    g.setFont (mono (9.5f));
    g.drawText ("by ymMatyy", 466, 414, 98, 18, juce::Justification::centredRight);

    if (tab == 1)
    {
        g.setFont (bold (9.5f));
        for (int f = 0; f < ids::numFx; ++f)
        {
            g.setColour (pal::mute);
            g.drawText (juce::String (ids::fxLabels[f]).toUpperCase(), kContent.getX() + 4, kGridY + f * kCellH,
                        kLabelW - 6, kCellH, juce::Justification::centredLeft);
        }
        g.setFont (mono (9.0f));
        for (int s = 0; s < ids::numSteps; ++s)
        {
            g.setColour (s == shownStep ? juce::Colours::white : pal::mute);
            g.drawText (juce::String (s + 1), kGridX + s * kCellW, kContent.getY(), kCellW, 16, juce::Justification::centred);
        }
    }
}

void PromiseBody::paintOverChildren (juce::Graphics& g)
{
    if (tab != 1 || shownStep < 0)
        return;

    const auto col = juce::Rectangle<float> ((float) (kGridX + shownStep * kCellW), (float) kGridY,
                                             (float) kCellW, (float) (kCellH * ids::numFx));
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRoundedRectangle (col, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawRoundedRectangle (col.reduced (0.5f), 4.0f, 1.0f);
}

void PromiseBody::resized()
{
    // header
    prevBtn.setBounds (160, 14, 28, 28);
    presetBox.setBounds (194, 14, 220, 28);
    nextBtn.setBounds (420, 14, 28, 28);
    saveBtn.setBounds (456, 14, 52, 28);
    delBtn.setBounds (512, 14, 44, 28);

    // manopole laterali
    inKnob.label.setBounds (14, 64, 78, 14);
    inKnob.slider.setBounds (14, 80, 78, 78);
    outKnob.label.setBounds (488, 64, 78, 14);
    outKnob.slider.setBounds (488, 80, 78, 78);

    // MAIN: 4 x 2
    const int bw = (kContent.getWidth() - 3 * 8) / 4;
    for (int i = 0; i < ids::numFx; ++i)
        mainBtn[(size_t) i].setBounds (kContent.getX() + (i % 4) * (bw + 8), kContent.getY() + 8 + (i / 4) * 88, bw, 80);

    // TABLE
    for (int s = 0; s < ids::numSteps; ++s)
        for (int f = 0; f < ids::numFx; ++f)
            cells[(size_t) s][(size_t) f].setBounds (kGridX + s * kCellW, kGridY + f * kCellH, kCellW, kCellH);

    // FX: combo in alto, poi 12 manopole (2 righe da 6)
    stepDiv.label.setBounds (kContent.getX(), kContent.getY(), 40, 24);
    stepDiv.box.setBounds   (kContent.getX() + 46, kContent.getY(), 80, 24);
    loopDiv.label.setBounds (kContent.getX() + 150, kContent.getY(), 90, 24);
    loopDiv.box.setBounds   (kContent.getX() + 246, kContent.getY(), 110, 24);

    Knob* knobs[] = { &stretchRate, &variDepth, &variTime, &spread, &blur, &dist,
                      &distLevel, &colorFreq, &colorAmt, &spaceAmt, &spaceSize, &mix };
    const int cw = kContent.getWidth() / 6;
    for (int i = 0; i < 12; ++i)
    {
        const int x = kContent.getX() + (i % 6) * cw;
        const int y = kContent.getY() + 30 + (i / 6) * 82;
        knobs[i]->slider.setBounds (x + 15, y, 62, 62);
        knobs[i]->label.setBounds (x, y + 62, cw, 14);
    }

    // GRANULAR: due righe di comandi, nove manopole, griglia da 64 celle
    {
        const int x0 = kContent.getX(), y0 = kContent.getY();

        gOnBtn.setBounds (x0, y0, 50, 24);
        gMode.label.setBounds (x0 + 58, y0, 38, 24);   gMode.box.setBounds (x0 + 98, y0, 78, 24);
        gEnv.label.setBounds (x0 + 184, y0, 30, 24);   gEnv.box.setBounds (x0 + 216, y0, 92, 24);
        gLoadBtn.setBounds (x0 + 316, y0, 54, 24);
        gName.setBounds (x0 + 376, y0, 176, 24);

        gRevBtn.setBounds (x0, y0 + 28, 74, 24);
        gFrzBtn.setBounds (x0 + 80, y0 + 28, 70, 24);
        gHoldBtn.setBounds (x0 + 156, y0 + 28, 56, 24);
        gSteps.label.setBounds (x0 + 222, y0 + 28, 44, 24);   gSteps.box.setBounds (x0 + 268, y0 + 28, 58, 24);
        gDiv.label.setBounds (x0 + 336, y0 + 28, 30, 24);     gDiv.box.setBounds (x0 + 368, y0 + 28, 66, 24);

        Knob* gk[] = { &gSize, &gPos, &gDensity, &gPitch, &gRPos, &gRPitch, &gRSize, &gSpread, &gMix };
        const int kw = kContent.getWidth() / 9;
        for (int i = 0; i < 9; ++i)
        {
            gk[i]->slider.setBounds (x0 + i * kw + 4, y0 + 56, kw - 8, 50);
            gk[i]->label.setBounds (x0 + i * kw, y0 + 106, kw, 12);
        }

        for (int c = 0; c < 64; ++c)
            gCells[(size_t) c].setBounds (x0 + (c % 16) * 34, y0 + 124 + (c / 16) * 18, 34, 18);
    }

    // tab
    for (int i = 0; i < 4; ++i)
        tabBtn[(size_t) i].setBounds (W / 2 - 168 + i * 84, kTabsY, 84, 30);
}

// ---------------------------------------------------------------- menu preset

void PromiseBody::rebuildPresetList()
{
    const auto current = presetBox.getText();
    presetBox.clear (juce::dontSendNotification);

    for (int i = 0; i < presets::count(); ++i)
        presetBox.addItem (presets::name (i), i + 1);

    const auto users = presets::userNames();
    if (users.size() > 0)
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("I TUOI PRESET");
        for (int i = 0; i < users.size(); ++i)
            presetBox.addItem (users[i], kUserBase + i);
    }

    if (current.isNotEmpty())
        presetBox.setText (current, juce::dontSendNotification);
    delBtn.setEnabled (presetBox.getSelectedId() >= kUserBase);
}

void PromiseBody::stepPreset (int delta)
{
    juce::Array<int> idList;
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        idList.add (presetBox.getItemId (i));

    if (idList.isEmpty())
        return;

    int pos = idList.indexOf (presetBox.getSelectedId());
    pos = pos < 0 ? 0 : (pos + delta + idList.size()) % idList.size();
    presetBox.setSelectedId (idList[pos], juce::sendNotification);
}

void PromiseBody::promptSave()
{
    auto* w = new juce::AlertWindow ("Salva preset", "Dai un nome al preset (se lo lasci vuoto lo nomino io):",
                                     juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", presetBox.getSelectedId() >= kUserBase ? presetBox.getText() : juce::String(), "Nome");
    w->addButton ("Salva", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annulla", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<PromiseBody> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;

        auto name = w->getTextEditorContents ("name").trim();
        if (name.isEmpty())
            name = "Preset " + juce::String (presets::userNames().size() + 1);

        if (! presets::saveUser (safe->proc.apvts, name))
            return;

        safe->rebuildPresetList();
        safe->presetBox.setText (juce::File::createLegalFileName (name), juce::dontSendNotification);
        safe->proc.apvts.state.setProperty ("presetLabel", safe->presetBox.getText(), nullptr);
        safe->delBtn.setEnabled (safe->presetBox.getSelectedId() >= kUserBase);
    }), true);
}

void PromiseBody::promptDelete()
{
    if (presetBox.getSelectedId() < kUserBase)
        return;

    const auto name = presetBox.getText();
    auto* w = new juce::AlertWindow ("Elimina preset", "Eliminare \"" + name + "\"?",
                                     juce::MessageBoxIconType::QuestionIcon);
    w->addButton ("Elimina", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annulla", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<PromiseBody> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, name] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;

        presets::deleteUser (name);
        safe->rebuildPresetList();
        safe->presetBox.setSelectedId (safe->proc.getCurrentProgram() + 1, juce::dontSendNotification);
        safe->proc.apvts.state.setProperty ("presetLabel", safe->presetBox.getText(), nullptr);
        safe->delBtn.setEnabled (false);
    }), true);
}

// ---------------------------------------------------------------- finestra ridimensionabile

PromiseEditor::PromiseEditor (PromiseProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p), body (p)
{
    addAndMakeVisible (body);

    setResizable (true, true);                                   // maniglia in basso a destra
    setResizeLimits (kBodyW * 3 / 4, kBodyH * 3 / 4,             // da 75% a 250%
                     kBodyW * 5 / 2, kBodyH * 5 / 2);
    getConstrainer()->setFixedAspectRatio ((double) kBodyW / (double) kBodyH);

    const int w = juce::jlimit (kBodyW * 3 / 4, kBodyW * 5 / 2,
                                (int) proc.apvts.state.getProperty ("uiWidth", kBodyW));
    setSize (w, (int) std::round ((double) w * kBodyH / kBodyW));
}

void PromiseEditor::resized()
{
    const float scale = (float) getWidth() / (float) kBodyW;
    body.setTransform (juce::AffineTransform::scale (scale));
    body.setBounds (0, 0, kBodyW, kBodyH);
    proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
}

// ---------------------------------------------------------------- valore scritto a mano

void PromiseBody::promptValue (juce::Slider& slider, const juce::String& title)
{
    auto* w = new juce::AlertWindow (title, "Scrivi un valore e premi Invio:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("v", slider.getTextFromValue (slider.getValue()), "");
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annulla", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<juce::Slider> safe (&slider);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;

        const auto text = w->getTextEditorContents ("v");
        safe->setValue (safe->getValueFromText (text), juce::sendNotificationSync);
    }), true);
}

// ---------------------------------------------------------------- display: forma d'onda del sample

void PromiseBody::paintWave (juce::Graphics& g, juce::Rectangle<float> area)
{
    const float cy = area.getCentreY(), half = area.getHeight() * 0.5f;

    g.setColour (pal::line);
    g.drawHorizontalLine ((int) cy, area.getX(), area.getRight());

    if (proc.getSampleName().isEmpty())
    {
        g.setColour (pal::mute);
        g.setFont (mono (10.0f));
        g.drawText ("CARICA UN SAMPLE (LOAD)", area.toNearestInt(), juce::Justification::centred);
        return;
    }

    const auto& peaks = proc.getSamplePeaks();
    g.setColour (pal::accent.withAlpha (0.85f));
    for (int k = 0; k < 256; ++k)
    {
        const float x = area.getX() + area.getWidth() * (float) k / 255.0f;
        const float h = juce::jmax (1.0f, peaks[(size_t) k] * half);
        g.drawVerticalLine ((int) x, cy - h, cy + h);
    }

    // posizione di lettura
    const float px = area.getX() + area.getWidth() * proc.apvts.getRawParameterValue ("g_pos")->load();
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.drawVerticalLine ((int) px, area.getY(), area.getBottom());

    // grani attivi: si illuminano solo se l'audio sta davvero girando (in pausa si spengono)
    const bool alive = (juce::Time::getMillisecondCounter() - proc.lastBlockMs.load()) < 250u;
    if (alive)
        for (int i = 0; i < GranularEngine::maxGrains; ++i)
        {
            const float v = proc.granular.vizPos (i);
            if (v < 0.0f)
                continue;
            const float x = area.getX() + area.getWidth() * v;
            g.setColour (pal::accent2.withAlpha (0.35f));
            g.fillEllipse (x - 5.0f, cy - 5.0f, 10.0f, 10.0f);
            g.setColour (juce::Colours::white);
            g.fillEllipse (x - 2.0f, cy - 2.0f, 4.0f, 4.0f);
        }
}
