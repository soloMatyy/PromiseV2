#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace
{
    constexpr double kTwoPi = 6.283185307179586;
}

PromiseProcessor::PromiseProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int s = 0; s < ids::numSteps; ++s)
        for (int f = 0; f < ids::numFx; ++f)
            stepFlag[(size_t) s][(size_t) f] = apvts.getRawParameterValue (ids::stepId (s, f));

    stepDivP     = apvts.getRawParameterValue ("step_div");
    mixP         = apvts.getRawParameterValue ("mix");
    gainP        = apvts.getRawParameterValue ("gain");
    loopDivP     = apvts.getRawParameterValue ("loop_div");
    stretchRateP = apvts.getRawParameterValue ("stretch_rate");
    variDepthP   = apvts.getRawParameterValue ("vari_depth");
    variTimeP    = apvts.getRawParameterValue ("vari_time");
    spreadP      = apvts.getRawParameterValue ("spread_amt");
    blurP        = apvts.getRawParameterValue ("blur_amt");
    distP        = apvts.getRawParameterValue ("dist_drive");
    colorFreqP   = apvts.getRawParameterValue ("color_freq");
    colorAmtP    = apvts.getRawParameterValue ("color_amt");
    spaceAmtP    = apvts.getRawParameterValue ("space_amt");
    spaceSizeP   = apvts.getRawParameterValue ("space_size");
    inGainP      = apvts.getRawParameterValue ("in_gain");
    distLevelP   = apvts.getRawParameterValue ("dist_level");

    for (int f = 0; f < ids::numFx; ++f)
        mainFlag[(size_t) f] = apvts.getRawParameterValue (ids::mainId (f));

    gOnP      = apvts.getRawParameterValue ("g_on");
    gModeP    = apvts.getRawParameterValue ("g_mode");
    gSizeP    = apvts.getRawParameterValue ("g_size");
    gPosP     = apvts.getRawParameterValue ("g_pos");
    gDensityP = apvts.getRawParameterValue ("g_density");
    gPitchP   = apvts.getRawParameterValue ("g_pitch");
    gRPosP    = apvts.getRawParameterValue ("g_rpos");
    gRPitchP  = apvts.getRawParameterValue ("g_rpitch");
    gRSizeP   = apvts.getRawParameterValue ("g_rsize");
    gRevP     = apvts.getRawParameterValue ("g_reverse");
    gFrzP     = apvts.getRawParameterValue ("g_freeze");
    gHoldP    = apvts.getRawParameterValue ("g_hold");
    gSpreadP  = apvts.getRawParameterValue ("g_spread");
    gEnvP     = apvts.getRawParameterValue ("g_env");
    gMixP     = apvts.getRawParameterValue ("g_mix");
    gStepsP   = apvts.getRawParameterValue ("g_steps");
    gDivP     = apvts.getRawParameterValue ("g_div");
    for (int c = 0; c < 64; ++c)
        gCellP[(size_t) c] = apvts.getRawParameterValue ("g_c" + juce::String (c));

    apvts.state.addListener (this);   // per ricaricare il sample salvato nel progetto o nel preset
}

bool PromiseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PromiseProcessor::prepareToPlay (double newSampleRate, int samplesPerBlock)
{
    sampleRate = newSampleRate;

    const int size = juce::nextPowerOfTwo ((int) (sampleRate * 5.0));
    hist.setSize (2, size);
    hist.clear();
    mask = size - 1;
    writeIdx = 0;

    grainSize = (int) (sampleRate * 0.08);
    grainSize += grainSize % 2;                       // pari, cosi' hop = G/2
    grainWin.resize ((size_t) grainSize);
    for (int i = 0; i < grainSize; ++i)
        grainWin[(size_t) i] = 0.5f - 0.5f * (float) std::cos (kTwoPi * i / grainSize);

    for (int ch = 0; ch < 2; ++ch)
    {
        colorFilter[ch].reset();
        blurAp[ch][0].prepare ((int) (sampleRate * 0.0053));
        blurAp[ch][1].prepare ((int) (sampleRate * 0.0081));
        blurLp[ch] = 0.0f;
    }

    spreadBuf.assign ((size_t) std::max (2, (int) (sampleRate * 0.012)), 0.0f);
    spreadPos = 0;

    reverb.setSampleRate (sampleRate);
    reverb.reset();

    wetBuf.setSize (2, samplesPerBlock);
    sendBuf.setSize (2, samplesPerBlock);
    granBuf.setSize (2, samplesPerBlock);
    granular.prepare (sampleRate);
    granDry = 1.0f;

    smoothCoef = 1.0f - (float) std::exp (-1.0 / (0.004 * sampleRate));   // ~4 ms
    srcBlend = 0.0f;
    for (auto& g : gate) g = 0.0f;
    lastMode = 0;
    lastStep = -1;
    freeRunPpq = 0.0;
}

float PromiseProcessor::readHist (int ch, double idx) const
{
    const auto i0 = (int64_t) std::floor (idx);
    const float fr = (float) (idx - (double) i0);
    const float* d = hist.getReadPointer (ch);
    const float a = d[i0 & mask];
    const float b = d[(i0 + 1) & mask];
    return a + (b - a) * fr;
}

void PromiseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    // ---------- parametri ----------
    const float mix        = mixP->load();
    const float outGain    = juce::Decibels::decibelsToGain (gainP->load());
    const int   divIdx     = (int) stepDivP->load();
    const int   loopDivIdx = (int) loopDivP->load();
    const float stretchRate = stretchRateP->load();
    const float variDepth  = variDepthP->load();
    const double variSteps = std::max (1.0f, variTimeP->load());
    const float spreadAmt  = spreadP->load();
    const float blurAmt    = blurP->load();
    const float drive      = 1.0f + distP->load() * 25.0f;
    const float colorAmt   = colorAmtP->load();
    const float spaceAmt   = spaceAmtP->load();
    const float distLevel  = juce::Decibels::decibelsToGain (distLevelP->load());
    const float eAlpha     = 1.0f - (float) std::exp (-1.0 / (0.08 * sampleRate));   // inseguitore di energia ~80 ms

    buffer.applyGain (juce::Decibels::decibelsToGain (inGainP->load()));
    lastStep = -1;   // rilegge gli interruttori MAIN e dello step a ogni blocco

    static const double stepQuarters[3] = { 0.5, 0.25, 0.125 };
    static const double loopFactor[4]   = { 0.5, 0.25, 0.125, 0.0625 };
    const double stepQ = stepQuarters[juce::jlimit (0, 2, divIdx)];
    const double loopF = loopFactor[juce::jlimit (0, 3, loopDivIdx)];

    colorFilter[0].setup (colorFreqP->load(), 0.9f, sampleRate);
    colorFilter[1].setup (colorFreqP->load(), 0.9f, sampleRate);

    const float blurFc = 12000.0f * std::pow (0.1f, blurAmt);               // 12 kHz -> 1.2 kHz
    const float blurA  = (float) std::exp (-kTwoPi * blurFc / sampleRate);

    juce::Reverb::Parameters rp;
    rp.roomSize = spaceSizeP->load();
    rp.damping = 0.45f;
    rp.wetLevel = 0.33f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    // ---------- trasporto ----------
    double bpm = 120.0, ppq = 0.0;
    bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())
                bpm = *b;
            playing = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition())
            {
                ppq = *p;
                havePpq = true;
            }
        }

    const double ppqPerSample = bpm / 60.0 / sampleRate;
    const bool useHost = playing && havePpq;
    if (! useHost)
        ppq = freeRunPpq;                  // transport fermo: sequencer libero, cosi' puoi provare il suono

    const double stepLenSamples = stepQ * 60.0 / bpm * sampleRate;

    wetBuf.setSize (2, n, false, false, true);
    sendBuf.setSize (2, n, false, false, true);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = buffer.getReadPointer (1);
    float* wL = wetBuf.getWritePointer (0);
    float* wR = wetBuf.getWritePointer (1);
    float* sL = sendBuf.getWritePointer (0);
    float* sR = sendBuf.getWritePointer (1);
    float* hL = hist.getWritePointer (0);
    float* hR = hist.getWritePointer (1);

    // ---------- pass 1: sequencer + effetti ----------
    for (int i = 0; i < n; ++i)
    {
        const double stepPos = (ppq + i * ppqPerSample) / stepQ;
        const double fl = std::floor (stepPos);
        const int step = (int) ((((int64_t) fl % ids::numSteps) + ids::numSteps) % ids::numSteps);

        if (step != lastStep)
        {
            lastStep = step;
            unsigned mask = 0;
            for (int f = 0; f < ids::numFx; ++f)
            {
                act[f] = mainFlag[(size_t) f]->load() > 0.5f
                      || stepFlag[(size_t) step][(size_t) f]->load() > 0.5f;
                if (act[f])
                    mask |= 1u << f;
            }
            activeMask.store (mask);
            currentStep.store (step);
        }

        const float dl = inL[i], dr = inR[i];

        // scrivi nel buffer circolare
        hL[writeIdx & mask] = dl;
        hR[writeIdx & mask] = dr;

        // --- sorgente: Loop > Varispeed > Stretch ---
        const int mode = act[ids::Loop] ? 1 : act[ids::Vari] ? 2 : act[ids::Stretch] ? 3 : 0;
        if (mode != lastMode)
        {
            lastMode = mode;
            if (mode == 1)
            {
                loopLen = std::max (64, (int) (stepLenSamples * loopF));
                loopStart = writeIdx - loopLen;
                loopPos = 0;
            }
            else if (mode == 2)
            {
                variDelay = 2.0;
                variProg = 0.0;
            }
            else if (mode == 3)
            {
                stretchHead = (double) writeIdx - 2.0 * grainSize;
                stretchCounter = 0;
                anchor[0] = anchor[1] = stretchHead;
            }
        }

        float sl = dl, sr = dr;

        if (mode == 1)           // LOOP: ripete una micro-porzione dell'audio appena passato
        {
            const int64_t idx = loopStart + loopPos;
            const float edge = (float) std::min (loopPos, loopLen - 1 - loopPos);
            const float fade = std::min (1.0f, edge / 48.0f);
            sl = hL[idx & mask] * fade;
            sr = hR[idx & mask] * fade;
            if (++loopPos >= loopLen)
                loopPos = 0;
        }
        else if (mode == 2)      // VARISPEED: rallentamento tipo nastro/vinile che si ferma
        {
            variProg = std::min (1.0, variProg + 1.0 / (variSteps * stepLenSamples));
            const double speed = 1.0 - (double) variDepth * std::pow (variProg, 1.5);
            variDelay += 1.0 - speed;
            variDelay = std::min (variDelay, (double) mask - 8.0);
            const double rd = (double) writeIdx - variDelay;
            const float g = (float) std::min (1.0, speed * 3.0);        // sfuma quando il nastro si ferma
            sl = readHist (0, rd) * g;
            sr = readHist (1, rd) * g;
        }
        else if (mode == 3)      // STRETCH: dilatazione granulare senza cambiare l'intonazione
        {
            const int hop = grainSize / 2;
            float ol = 0.0f, orr = 0.0f;
            for (int k = 0; k < 2; ++k)
            {
                const int t = (stretchCounter + k * hop) % grainSize;
                if (t == 0)
                    anchor[k] = stretchHead;
                const float w = grainWin[(size_t) t];
                ol  += w * readHist (0, anchor[k] + t);
                orr += w * readHist (1, anchor[k] + t);
            }
            sl = ol;
            sr = orr;
            stretchCounter = (stretchCounter + 1) % grainSize;
            stretchHead += (double) stretchRate;
            if ((double) writeIdx - stretchHead > (double) mask - 2.0 * grainSize)
                stretchHead = (double) writeIdx - 2.0 * grainSize;
        }

        srcBlend += ((mode != 0 ? 1.0f : 0.0f) - srcBlend) * smoothCoef;
        float l = dl + (sl - dl) * srcBlend;
        float r = dr + (sr - dr) * srcBlend;

        // gate morbidi per gli effetti a valle
        for (int f = ids::Spread; f < ids::numFx; ++f)
            gate[f] += ((act[f] ? 1.0f : 0.0f) - gate[f]) * smoothCoef;

        // --- DISTORT ---
        {
            // La saturazione alza il volume dei segnali bassi. Confronto l'energia prima e dopo
            // e riporto il Distort allo stesso volume dell'originale; "Distort Level" aggiusta a gusto.
            const float dL = std::tanh (l * drive);
            const float dR = std::tanh (r * drive);
            distEIn  += (0.5f * (l * l + r * r)    - distEIn)  * eAlpha;
            distEOut += (0.5f * (dL * dL + dR * dR) - distEOut) * eAlpha;
            const float comp = juce::jlimit (0.05f, 1.5f, std::sqrt ((distEIn + 1.0e-6f) / (distEOut + 1.0e-6f)));
            const float oL = dL * comp * distLevel;
            const float oR = dR * comp * distLevel;
            l += (oL - l) * gate[ids::Dist];
            r += (oR - r) * gate[ids::Dist];
        }

        // --- COLOR (passa-banda "radio / telefono") ---
        {
            const float bl = colorFilter[0].bandpass (l) * 1.5f;
            const float br = colorFilter[1].bandpass (r) * 1.5f;
            const float a = gate[ids::Color] * colorAmt;
            l += (bl - l) * a;
            r += (br - r) * a;
        }

        // --- BLUR (diffusione + lowpass: ammorbidisce i transienti) ---
        {
            float bl = blurAp[0][1].process (blurAp[0][0].process (l));
            float br = blurAp[1][1].process (blurAp[1][0].process (r));
            blurLp[0] = (1.0f - blurA) * bl + blurA * blurLp[0];
            blurLp[1] = (1.0f - blurA) * br + blurA * blurLp[1];
            const float a = gate[ids::Blur] * (0.4f + 0.6f * blurAmt);
            l += (blurLp[0] - l) * a;
            r += (blurLp[1] - r) * a;
        }

        // --- SPREAD (mid/side + decorrelazione per allargare anche i segnali mono) ---
        {
            const float M = 0.5f * (l + r);
            float S = 0.5f * (l - r);
            const float md = spreadBuf[(size_t) spreadPos];
            spreadBuf[(size_t) spreadPos] = M;
            if (++spreadPos >= (int) spreadBuf.size())
                spreadPos = 0;
            const float g = gate[ids::Spread] * spreadAmt;
            S *= 1.0f + g * 2.0f;
            const float d = md * g * 0.5f;
            l = M + S + d;
            r = M - S - d;
        }

        // --- SPACE: mandata al riverbero (elaborato nel pass 2) ---
        sL[i] = l * gate[ids::Space];
        sR[i] = r * gate[ids::Space];

        wL[i] = l;
        wR[i] = r;

        ++writeIdx;
    }

    freeRunPpq = ppq + n * ppqPerSample;
    speedNow.store (lastMode == 2 ? (float) (1.0 - (double) variDepth * std::pow (variProg, 1.5))
                  : lastMode == 3 ? stretchRate : 1.0f);

    // ---------- modulo GRANULAR (indipendente: da spento il suono resta identico) ----------
    lastBlockMs.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);

    if (auto* fresh = pendingSample.exchange (nullptr))   // nuovo sample pronto
    {
        activeSample = fresh;
        granular.setSample (activeSample);
    }

    int numEv = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if ((m.isNoteOn() || m.isNoteOff()) && numEv < (int) evBuf.size())
            evBuf[(size_t) numEv++] = { juce::jlimit (0, n - 1, meta.samplePosition), m.getNoteNumber(), m.isNoteOn() };
    }

    const bool granOn = gOnP->load() > 0.5f;
    const float granMix = gMixP->load();

    granBuf.setSize (2, n, false, false, true);
    granBuf.clear();

    GranularSettings gs;
    gs.on      = granOn;
    gs.mode    = (int) gModeP->load();
    gs.env     = (int) gEnvP->load();
    gs.div     = (int) gDivP->load();
    gs.reverse = gRevP->load() > 0.5f;
    gs.freeze  = gFrzP->load() > 0.5f;
    gs.hold    = gHoldP->load() > 0.5f;
    gs.sizeMs  = gSizeP->load();
    gs.pos     = gPosP->load();
    gs.density = gDensityP->load();
    gs.pitch   = gPitchP->load();
    gs.rpos    = gRPosP->load();
    gs.rpitch  = gRPitchP->load();
    gs.rsize   = gRSizeP->load();
    gs.spread  = gSpreadP->load();
    static const int stepsTable[8] = { 4, 8, 12, 16, 24, 32, 48, 64 };
    gs.steps = stepsTable[juce::jlimit (0, 7, (int) gStepsP->load())];
    for (size_t c = 0; c < 64; ++c)
        gs.cells[c] = gCellP[c]->load() > 0.5f;

    const bool granActive = granular.process (granBuf.getWritePointer (0), granBuf.getWritePointer (1), n, gs,
                                              ppq, ppqPerSample, evBuf.data(), numEv);
    const float* gL = granBuf.getReadPointer (0);
    const float* gR = granBuf.getReadPointer (1);
    const float dryTarget = (granOn && granular.hasSample()) ? (1.0f - granMix) : 1.0f;

    // ---------- pass 2: riverbero + Mix globale ----------
    reverb.processStereo (sL, sR, n);

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float dryL = outL[i], dryR = outR[i];
        const float wl = wL[i] + sL[i] * spaceAmt;
        const float wr = wR[i] + sR[i] * spaceAmt;
        float l = dryL * (1.0f - mix) + wl * mix;
        float r = dryR * (1.0f - mix) + wr * mix;

        granDry += (dryTarget - granDry) * smoothCoef;
        if (granActive || granDry != 1.0f)
        {
            l = l * granDry + gL[i] * granMix;
            r = r * granDry + gR[i] * granMix;
        }

        outL[i] = l * outGain;
        outR[i] = r * outGain;
    }
}

int PromiseProcessor::getNumPrograms()
{
    return presets::count();
}

void PromiseProcessor::setCurrentProgram (int index)
{
    currentProgramIdx = juce::jlimit (0, presets::count() - 1, index);
    presets::apply (*this, apvts, currentProgramIdx);
}

const juce::String PromiseProcessor::getProgramName (int index)
{
    return presets::name (index);
}

// ---------------------------------------------------------------- sample del modulo GRANULAR

bool PromiseProcessor::loadSample (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 64)
        return false;

    const int maxLen = (int) std::min<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 120.0));
    const int chans = (int) std::min<unsigned int> (reader->numChannels, 2u);

    auto data = std::make_unique<SampleData>();
    data->data.setSize (chans, maxLen);
    reader->read (&data->data, 0, maxLen, 0, true, chans > 1);
    data->sampleRate = reader->sampleRate;
    data->length = maxLen;
    data->name = file.getFileName();

    // picchi normalizzati per la visualizzazione
    float biggest = 0.0f;
    for (int k = 0; k < 256; ++k)
    {
        const int a = (int) ((juce::int64) k * maxLen / 256);
        const int b = juce::jmax (a + 1, (int) ((juce::int64) (k + 1) * maxLen / 256));
        float pk = 0.0f;
        for (int ch = 0; ch < chans; ++ch)
            pk = juce::jmax (pk, data->data.getMagnitude (ch, a, juce::jmin (b - a, maxLen - a)));
        samplePeaks[(size_t) k] = pk;
        biggest = juce::jmax (biggest, pk);
    }
    if (biggest > 0.0f)
        for (auto& p : samplePeaks)
            p /= biggest;

    sampleName = data->name;
    loadedPath = file.getFullPathName();
    apvts.state.setProperty ("granSamplePath", loadedPath, nullptr);

    auto* raw = data.get();
    keepAlive.push_back (std::move (data));
    while (keepAlive.size() > 4)
        keepAlive.erase (keepAlive.begin());   // solo i sample piu' vecchi, mai quello in uso
    pendingSample.store (raw);
    return true;
}

void PromiseProcessor::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree == apvts.state && property == juce::Identifier ("granSamplePath"))
        triggerAsyncUpdate();
}

void PromiseProcessor::handleAsyncUpdate()
{
    const auto path = apvts.state.getProperty ("granSamplePath").toString();
    if (path.isNotEmpty() && path != loadedPath)
        loadSample (juce::File (path));
}

juce::AudioProcessorEditor* PromiseProcessor::createEditor()
{
    return new PromiseEditor (*this);
}

void PromiseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PromiseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PromiseProcessor();
}
