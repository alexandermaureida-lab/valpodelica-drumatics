#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Engine.h"

class DrumaticsAudioProcessor : public juce::AudioProcessor
{
public:
    DrumaticsAudioProcessor();
    ~DrumaticsAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Valpodelica Drumatics"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return drumatics::kNumPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- API para la interfaz
    void loadPreset (int index);
    void mutate();
    int  getStyleIndex() const;
    int  getPatternIndex() const;
    juce::String getPresetDisplayName() const { return presetName; }
    void triggerPadFromUI (int pad, float velocity);   // seguro entre hilos
    void setLatch (bool on);

    // visualización
    static constexpr int kSeismoSize = 1024;           // 1 punto = 128 muestras
    void copySeismo (float* dest, int num) const;      // los últimos `num` picos (más nuevo al final)
    uint32_t getHitSerial (int pad) const { return hitSerial[(size_t) pad].load(); }
    float getHitVelocity (int pad) const { return hitVel[(size_t) pad].load(); }
    float getOutputLevel() const { return outLevel.load(); }
    int   getActiveVoices() const { return activeVoices.load(); }
    int   getPlayingPattern() const { return uiPattern.load(); }
    int   getPlayingStep() const { return uiStep.load(); }
    float getEffectiveIntensity() const { return uiIntensity.load(); }

    float dbgPreLimPeak = 0.0f;   // diagnóstico (arnés de prueba)
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String padParamId (int pad, const char* what) { return "p" + juce::String (pad) + "_" + what; }

private:
    struct Event { int offset; int pad; float vel; };
    void fillContext (double bpm);
    void hit (int pad, float vel);
    void handleMidi (const juce::MidiMessage& m, std::vector<Event>& evs, int offset);
    void runSequencer (int numSamples, std::vector<Event>& evs);
    void setParam (const juce::String& id, float value);

    drumatics::VoiceManager voices;
    drumatics::HitContext ctx;
    drumatics::Glue glue;
    drumatics::PreDelay preDelay;
    drumatics::Svf toneL, toneR, hpL, hpR;
    juce::Reverb reverb;
    juce::AudioBuffer<float> sendBuf;
    std::vector<Event> events, future;

    double sr = 48000.0;
    float modWheel = 0.0f;
    float crushHoldL = 0, crushHoldR = 0, crushPhase = 0;
    float limGain = 1.0f, limRelease = 0.0002f;
    juce::SmoothedValue<float> sVolume, sDist, sHall, sWidth;

    // secuenciador
    int heldPatternNote = -1;
    float heldPatternVel = 1.0f;
    int lastPlaying = -1;
    double internalPpq = 0.0;
    double bpmNow = 120.0;

    int currentPreset = 0;
    juce::String presetName { "Titanes" };

    std::array<std::atomic<float>, drumatics::kNumPads> pendingHit;
    std::array<std::atomic<uint32_t>, drumatics::kNumPads> hitSerial;
    std::array<std::atomic<float>, drumatics::kNumPads> hitVel;
    std::array<float, kSeismoSize> seismo {};
    std::atomic<int> seismoWrite { 0 };
    float seismoAcc = 0.0f; int seismoCount = 0;
    std::atomic<float> outLevel { 0.0f }, uiIntensity { 0.0f };
    std::atomic<int> activeVoices { 0 }, uiPattern { -1 }, uiStep { -1 };

    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumaticsAudioProcessor)
};
