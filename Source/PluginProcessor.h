#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "Params.h"
#include "Effects.h"
#include "Granular.h"

class PromiseProcessor : public juce::AudioProcessor,
                         private juce::ValueTree::Listener,
                         private juce::AsyncUpdater
{
public:
    PromiseProcessor();
    ~PromiseProcessor() override
    {
        apvts.state.removeListener (this);
        cancelPendingUpdate();
    }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Promise"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgramIdx; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> currentStep { -1 };   // letto dall'editor per evidenziare lo step
    std::atomic<unsigned> activeMask { 0 };  // bit f = effetto f attivo adesso
    std::atomic<float> speedNow { 1.0f };    // velocita' di lettura corrente (display)

    // --- modulo GRANULAR ---
    GranularEngine granular;                       // l'editor legge solo valori atomici (grafica)
    std::atomic<juce::uint32> lastBlockMs { 0 };   // istante dell'ultimo blocco audio elaborato
    bool loadSample (const juce::File& file);      // solo dal thread dei messaggi
    juce::String getSampleName() const { return sampleName; }
    const std::array<float, 256>& getSamplePeaks() const { return samplePeaks; }

private:
    float readHist (int ch, double idx) const;

    // Parametri (puntatori grezzi, letti nel thread audio)
    std::array<std::array<std::atomic<float>*, ids::numFx>, ids::numSteps> stepFlag {};
    std::atomic<float> *stepDivP, *mixP, *gainP, *loopDivP, *stretchRateP, *variDepthP, *variTimeP,
                       *spreadP, *blurP, *distP, *colorFreqP, *colorAmtP, *spaceAmtP, *spaceSizeP;

    std::atomic<float> *inGainP = nullptr, *distLevelP = nullptr;
    std::array<std::atomic<float>*, ids::numFx> mainFlag {};
    int currentProgramIdx = 0;
    float distEIn = 0.0f, distEOut = 0.0f;   // energie per il controllo automatico del volume del Distort

    double sampleRate = 44100.0;

    // Buffer circolare dell'audio recente (serve a loop / stretch / varispeed)
    juce::AudioBuffer<float> hist;
    int64_t mask = 0;
    int64_t writeIdx = 0;

    // Trasporto
    double freeRunPpq = 0.0;
    int lastStep = -1;
    bool act[ids::numFx] {};

    // Sorgente: 0 = dry, 1 = loop, 2 = varispeed, 3 = stretch
    int lastMode = 0;
    float srcBlend = 0.0f;
    float gate[ids::numFx] {};
    float smoothCoef = 0.01f;

    // Loop
    int64_t loopStart = 0;
    int loopLen = 1, loopPos = 0;

    // Varispeed
    double variDelay = 2.0;
    double variProg = 0.0;

    // Stretch granulare (2 grani sovrapposti, finestra di Hann)
    int grainSize = 4096;
    std::vector<float> grainWin;
    double stretchHead = 0.0;
    double anchor[2] { 0.0, 0.0 };
    int stretchCounter = 0;

    // Effetti a valle
    Svf colorFilter[2];
    AllPass blurAp[2][2];
    float blurLp[2] { 0.0f, 0.0f };
    std::vector<float> spreadBuf;
    int spreadPos = 0;
    juce::Reverb reverb;

    juce::AudioBuffer<float> wetBuf, sendBuf;

    // --- modulo GRANULAR ---
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void handleAsyncUpdate() override;

    std::atomic<float> *gOnP = nullptr, *gModeP = nullptr, *gSizeP = nullptr, *gPosP = nullptr, *gDensityP = nullptr,
                       *gPitchP = nullptr, *gRPosP = nullptr, *gRPitchP = nullptr, *gRSizeP = nullptr, *gRevP = nullptr,
                       *gFrzP = nullptr, *gHoldP = nullptr, *gSpreadP = nullptr, *gEnvP = nullptr, *gMixP = nullptr,
                       *gStepsP = nullptr, *gDivP = nullptr;
    std::array<std::atomic<float>*, 64> gCellP {};

    std::atomic<SampleData*> pendingSample { nullptr };   // passaggio sample: thread messaggi -> audio
    SampleData* activeSample = nullptr;                   // usato solo dal thread audio
    std::vector<std::unique_ptr<SampleData>> keepAlive;   // gestito solo dal thread dei messaggi
    juce::String sampleName, loadedPath;
    std::array<float, 256> samplePeaks {};
    std::array<MidiEv, 256> evBuf {};
    juce::AudioBuffer<float> granBuf;
    float granDry = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PromiseProcessor)
};
