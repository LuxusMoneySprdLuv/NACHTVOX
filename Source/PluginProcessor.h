#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <vector>

class NachtvoxAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int kNumPresets = 5;

    NachtvoxAudioProcessor();
    ~NachtvoxAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    using juce::AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    void applyPreset (int index);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    // Lock-free telemetry for the UI
    std::atomic<float> inputLevelL     { 0.0f };
    std::atomic<float> inputLevelR     { 0.0f };
    std::atomic<float> outputLevelL    { 0.0f };
    std::atomic<float> outputLevelR    { 0.0f };
    std::atomic<float> gainReductionDb { 0.0f }; // >= 0.0f dB of compression reduction
    std::atomic<float> duckAmount      { 0.0f }; // 0.0f = open bloom, 1.0f = fully ducked

private:
    // Allocation-free Direct Form II Transposed biquad filter
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0;
        double a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;

        void reset() noexcept
        {
            z1 = 0.0;
            z2 = 0.0;
        }

        void setHighPass (double sampleRate, double freqHz, double q) noexcept;
        void setPeak (double sampleRate, double freqHz, double q, double gainDb) noexcept;
        void setHighShelf (double sampleRate, double freqHz, double q, double gainDb) noexcept;
        void setLowPass (double sampleRate, double freqHz, double q) noexcept;

        inline float processSample (float input) noexcept
        {
            const double x = static_cast<double> (input);
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return static_cast<float> (y);
        }
    };

    struct PresetData
    {
        const char* name;
        float clean;
        float drive;
        float smash;
        float air;
        float doubleFx;
        float space;
        float mix;
        float outputDb;
        bool  bypass;
    };

    void updateFilterCoefficients (float cleanNorm, float airNorm) noexcept;
    void resetDspState() noexcept;
    void processSubBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept;
    static float softLimit (float sample) noexcept;
    static float readDelayCubic (const std::vector<float>& delayBuf, int writePos, float delaySamples) noexcept;

    // Cached atomic parameter pointers
    std::atomic<float>* cleanParam    = nullptr;
    std::atomic<float>* driveParam    = nullptr;
    std::atomic<float>* smashParam    = nullptr;
    std::atomic<float>* airParam      = nullptr;
    std::atomic<float>* doubleFxParam = nullptr;
    std::atomic<float>* spaceParam    = nullptr;
    std::atomic<float>* mixParam      = nullptr;
    std::atomic<float>* outputDbParam = nullptr;
    std::atomic<float>* bypassParam   = nullptr;

    // Smoothed control values
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> cleanSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smashSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> airSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> doubleSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> spaceSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGainSmoothed;

    double currentSampleRate = 48000.0;
    int maxPreparedBlockSize = 512;
    int currentPresetIndex   = 0;
    bool wasBypassed         = false;

    // Pre-allocated dry copy buffer for global parallel mix & ducking detector
    juce::AudioBuffer<float> dryBuffer;

    // Stage 1: Clean (HPF + Mud Dip)
    std::array<Biquad, 2> hpfFilters;
    std::array<Biquad, 2> mudFilters;

    // Stage 2: Drive (2x oversampled asymmetric tube/tape waveshaper + tilt + DC block)
    juce::dsp::Oversampling<float> oversampler { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    std::array<float, 2> preEmphState  { 0.0f, 0.0f };
    std::array<float, 2> deEmphState   { 0.0f, 0.0f };
    std::array<float, 2> dcBlockXState { 0.0f, 0.0f };
    std::array<float, 2> dcBlockYState { 0.0f, 0.0f };
    float dcBlockCoeff = 0.998f;

    // Stage 3: Smash (stereo-linked vocal compressor)
    float compEnvLinear = 0.0f;
    float grSmoothDb    = 0.0f;

    // Stage 4: Air (presence bump + silky high shelf)
    std::array<Biquad, 2> presenceFilters;
    std::array<Biquad, 2> airShelfFilters;

    // Stage 5: Stereo vocal doubler (modulated 7-19 ms opposing LFO delays)
    std::vector<float> doubleBufL;
    std::vector<float> doubleBufR;
    int doubleWritePos = 0;
    double doubleLfoPhase = 0.0;
    std::array<Biquad, 2> doubleLowpass;

    // Stage 6: Space (dark slap-delay -> reverb, auto-ducked by dry vocal envelope)
    std::vector<float> slapBufL;
    std::vector<float> slapBufR;
    int slapWritePos = 0;
    std::array<Biquad, 2> slapLowpass;
    std::array<Biquad, 2> slapHighpass;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    juce::AudioBuffer<float> spaceBuffer;
    float lastReverbSpace = -1.0f;

    // Dry vocal envelope follower for auto-ducking
    float duckEnv       = 0.0f;
    float prevDuckRaw   = 0.0f;
    float duckAttackC   = 0.0f;
    float duckReleaseC  = 0.0f;

    // Control-rate coefficient update counter
    int controlCounter = 0;

    static const std::array<PresetData, kNumPresets> kPresets;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NachtvoxAudioProcessor)
};
