#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kMinSafeLevel   = 1.0e-6f;
constexpr int   kControlRate    = 32;
constexpr float kDoubleLfoHz    = 0.72f;
constexpr float kSlapDelayMsL   = 185.0f;
constexpr float kSlapDelayMsR   = 255.0f;
constexpr float kDoubleMaxMs    = 40.0f;
constexpr float kSlapMaxMs      = 320.0f;
constexpr float kLimiterKnee    = 0.96f;
constexpr float kLimiterRange   = 1.0f - kLimiterKnee;

inline void setParamValueWithGesture (juce::AudioProcessorValueTreeState& state,
                                      const char* paramId,
                                      float plainValue)
{
    if (auto* param = state.getParameter (paramId))
    {
        const float norm = param->convertTo0to1 (plainValue);
        param->beginChangeGesture();
        param->setValueNotifyingHost (norm);
        param->endChangeGesture();
    }
}
} // namespace

//==============================================================================
const std::array<NachtvoxAudioProcessor::PresetData, NachtvoxAudioProcessor::kNumPresets>
NachtvoxAudioProcessor::kPresets = {{
    // Name              clean  drive  smash  air    dbl    space  mix    outDb  bypass
    { "Clean Smoke",     35.0f, 25.0f, 40.0f, 30.0f, 20.0f, 35.0f, 85.0f,  0.0f, false },
    { "Purple Hook",     45.0f, 42.0f, 58.0f, 48.0f, 44.0f, 52.0f, 92.0f, -1.0f, false },
    { "Cloud Adlibs",    65.0f, 22.0f, 52.0f, 26.0f, 72.0f, 78.0f, 95.0f, -2.5f, false },
    { "Syrup Dream",     30.0f, 64.0f, 68.0f, 18.0f, 36.0f, 66.0f, 88.0f, -1.5f, false },
    { "Late Night Raw",  50.0f, 18.0f, 32.0f, 55.0f, 10.0f, 18.0f, 78.0f,  0.5f, false }
}};

//==============================================================================
void NachtvoxAudioProcessor::Biquad::setHighPass (double sampleRate, double freqHz, double q) noexcept
{
    const double clampedFreq = std::clamp (freqHz, 10.0, sampleRate * 0.45);
    const double omega = juce::MathConstants<double>::twoPi * clampedFreq / sampleRate;
    const double sn = std::sin (omega);
    const double cs = std::cos (omega);
    const double alpha = sn / (2.0 * q);
    const double a0Inv = 1.0 / (1.0 + alpha);

    b0 = ((1.0 + cs) * 0.5) * a0Inv;
    b1 = (-(1.0 + cs)) * a0Inv;
    b2 = ((1.0 + cs) * 0.5) * a0Inv;
    a1 = (-2.0 * cs) * a0Inv;
    a2 = (1.0 - alpha) * a0Inv;
}

void NachtvoxAudioProcessor::Biquad::setPeak (double sampleRate, double freqHz, double q, double gainDb) noexcept
{
    const double clampedFreq = std::clamp (freqHz, 10.0, sampleRate * 0.45);
    const double a = std::pow (10.0, gainDb / 40.0);
    const double omega = juce::MathConstants<double>::twoPi * clampedFreq / sampleRate;
    const double sn = std::sin (omega);
    const double cs = std::cos (omega);
    const double alpha = sn / (2.0 * q);
    const double a0Inv = 1.0 / (1.0 + alpha / a);

    b0 = (1.0 + alpha * a) * a0Inv;
    b1 = (-2.0 * cs) * a0Inv;
    b2 = (1.0 - alpha * a) * a0Inv;
    a1 = (-2.0 * cs) * a0Inv;
    a2 = (1.0 - alpha / a) * a0Inv;
}

void NachtvoxAudioProcessor::Biquad::setHighShelf (double sampleRate, double freqHz, double q, double gainDb) noexcept
{
    const double clampedFreq = std::clamp (freqHz, 10.0, sampleRate * 0.45);
    const double a = std::pow (10.0, gainDb / 40.0);
    const double sqrtA = std::sqrt (a);
    const double omega = juce::MathConstants<double>::twoPi * clampedFreq / sampleRate;
    const double sn = std::sin (omega);
    const double cs = std::cos (omega);
    const double alpha = sn / (2.0 * q);
    const double twoSqrtAAlpha = 2.0 * sqrtA * alpha;
    const double a0Inv = 1.0 / ((a + 1.0) - (a - 1.0) * cs + twoSqrtAAlpha);

    b0 = (a * ((a + 1.0) + (a - 1.0) * cs + twoSqrtAAlpha)) * a0Inv;
    b1 = (-2.0 * a * ((a - 1.0) + (a + 1.0) * cs)) * a0Inv;
    b2 = (a * ((a + 1.0) + (a - 1.0) * cs - twoSqrtAAlpha)) * a0Inv;
    a1 = (2.0 * ((a - 1.0) - (a + 1.0) * cs)) * a0Inv;
    a2 = ((a + 1.0) - (a - 1.0) * cs - twoSqrtAAlpha) * a0Inv;
}

void NachtvoxAudioProcessor::Biquad::setLowPass (double sampleRate, double freqHz, double q) noexcept
{
    const double clampedFreq = std::clamp (freqHz, 10.0, sampleRate * 0.45);
    const double omega = juce::MathConstants<double>::twoPi * clampedFreq / sampleRate;
    const double sn = std::sin (omega);
    const double cs = std::cos (omega);
    const double alpha = sn / (2.0 * q);
    const double a0Inv = 1.0 / (1.0 + alpha);

    b0 = ((1.0 - cs) * 0.5) * a0Inv;
    b1 = (1.0 - cs) * a0Inv;
    b2 = ((1.0 - cs) * 0.5) * a0Inv;
    a1 = (-2.0 * cs) * a0Inv;
    a2 = (1.0 - alpha) * a0Inv;
}

//==============================================================================
NachtvoxAudioProcessor::NachtvoxAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    cleanParam    = apvts.getRawParameterValue ("clean");
    driveParam    = apvts.getRawParameterValue ("drive");
    smashParam    = apvts.getRawParameterValue ("smash");
    airParam      = apvts.getRawParameterValue ("air");
    doubleFxParam = apvts.getRawParameterValue ("double_fx");
    spaceParam    = apvts.getRawParameterValue ("space");
    mixParam      = apvts.getRawParameterValue ("mix");
    outputDbParam = apvts.getRawParameterValue ("output_db");
    bypassParam   = apvts.getRawParameterValue ("bypass");
}

NachtvoxAudioProcessor::~NachtvoxAudioProcessor() = default;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout NachtvoxAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve (9);

    const auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%");
    const auto dbAttributes      = juce::AudioParameterFloatAttributes().withLabel ("dB");

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "clean", 1 },
        "Clean",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        35.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 },
        "Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        25.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "smash", 1 },
        "Smash",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        40.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "air", 1 },
        "Air",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        30.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "double_fx", 1 },
        "Double",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        20.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "space", 1 },
        "Space",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        35.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 },
        "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        85.0f,
        percentAttributes));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output_db", 1 },
        "Output",
        juce::NormalisableRange<float> (-18.0f, 12.0f, 0.1f),
        0.0f,
        dbAttributes));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 },
        "Bypass",
        false));

    return { params.begin(), params.end() };
}

//==============================================================================
const juce::String NachtvoxAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool NachtvoxAudioProcessor::acceptsMidi() const
{
    return false;
}

bool NachtvoxAudioProcessor::producesMidi() const
{
    return false;
}

bool NachtvoxAudioProcessor::isMidiEffect() const
{
    return false;
}

double NachtvoxAudioProcessor::getTailLengthSeconds() const
{
    return 2.5;
}

//==============================================================================
int NachtvoxAudioProcessor::getNumPrograms()
{
    return kNumPresets;
}

int NachtvoxAudioProcessor::getCurrentProgram()
{
    return currentPresetIndex;
}

void NachtvoxAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String NachtvoxAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < kNumPresets)
        return juce::String (kPresets[static_cast<size_t> (index)].name);

    return {};
}

void NachtvoxAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void NachtvoxAudioProcessor::applyPreset (int index)
{
    const int clamped = juce::jlimit (0, kNumPresets - 1, index);
    currentPresetIndex = clamped;

    const auto& p = kPresets[static_cast<size_t> (clamped)];
    setParamValueWithGesture (apvts, "clean",     p.clean);
    setParamValueWithGesture (apvts, "drive",     p.drive);
    setParamValueWithGesture (apvts, "smash",     p.smash);
    setParamValueWithGesture (apvts, "air",       p.air);
    setParamValueWithGesture (apvts, "double_fx", p.doubleFx);
    setParamValueWithGesture (apvts, "space",     p.space);
    setParamValueWithGesture (apvts, "mix",       p.mix);
    setParamValueWithGesture (apvts, "output_db", p.outputDb);
    setParamValueWithGesture (apvts, "bypass",    p.bypass ? 1.0f : 0.0f);
}

//==============================================================================
void NachtvoxAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = std::max (8000.0, sampleRate);
    maxPreparedBlockSize = std::max (64, samplesPerBlock);

    constexpr double smoothSeconds = 0.025;
    cleanSmoothed.reset      (currentSampleRate, smoothSeconds);
    driveSmoothed.reset      (currentSampleRate, smoothSeconds);
    smashSmoothed.reset      (currentSampleRate, smoothSeconds);
    airSmoothed.reset        (currentSampleRate, smoothSeconds);
    doubleSmoothed.reset     (currentSampleRate, smoothSeconds);
    spaceSmoothed.reset      (currentSampleRate, smoothSeconds);
    mixSmoothed.reset        (currentSampleRate, smoothSeconds);
    outputGainSmoothed.reset (currentSampleRate, smoothSeconds);

    cleanSmoothed.setCurrentAndTargetValue      (cleanParam->load() * 0.01f);
    driveSmoothed.setCurrentAndTargetValue      (driveParam->load() * 0.01f);
    smashSmoothed.setCurrentAndTargetValue      (smashParam->load() * 0.01f);
    airSmoothed.setCurrentAndTargetValue        (airParam->load() * 0.01f);
    doubleSmoothed.setCurrentAndTargetValue     (doubleFxParam->load() * 0.01f);
    spaceSmoothed.setCurrentAndTargetValue      (spaceParam->load() * 0.01f);
    mixSmoothed.setCurrentAndTargetValue        (mixParam->load() * 0.01f);
    outputGainSmoothed.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputDbParam->load()));

    // Pre-allocate scratch buffers
    dryBuffer.setSize (2, maxPreparedBlockSize, false, true, false);
    spaceBuffer.setSize (2, maxPreparedBlockSize, false, true, false);

    // Stage 2: 2x oversampler
    oversampler.initProcessing (static_cast<size_t> (maxPreparedBlockSize));
    dcBlockCoeff = static_cast<float> (1.0 - (juce::MathConstants<double>::twoPi * 15.0 / (currentSampleRate)));

    // Stage 5: Doubler delay lines (~40 ms headroom)
    const int doubleSize = static_cast<int> (std::ceil (currentSampleRate * (kDoubleMaxMs * 0.001))) + 8;
    doubleBufL.assign (static_cast<size_t> (doubleSize), 0.0f);
    doubleBufR.assign (static_cast<size_t> (doubleSize), 0.0f);

    // Stage 6: Slap delay lines (~320 ms headroom)
    const int slapSize = static_cast<int> (std::ceil (currentSampleRate * (kSlapMaxMs * 0.001))) + 8;
    slapBufL.assign (static_cast<size_t> (slapSize), 0.0f);
    slapBufR.assign (static_cast<size_t> (slapSize), 0.0f);

    // Reverb setup
    juce::dsp::ProcessSpec reverbSpec {};
    reverbSpec.sampleRate = currentSampleRate;
    reverbSpec.maximumBlockSize = static_cast<juce::uint32> (maxPreparedBlockSize);
    reverbSpec.numChannels = 2;
    reverb.prepare (reverbSpec);

    reverbParams.roomSize   = 0.6f;
    reverbParams.damping    = 0.57f;
    reverbParams.wetLevel   = 0.65f;
    reverbParams.dryLevel   = 0.35f;
    reverbParams.width      = 1.0f;
    reverbParams.freezeMode = 0.0f;
    reverb.setParameters (reverbParams);
    lastReverbSpace = -1.0f;

    // Static tone-shaping filters for FX paths
    for (size_t ch = 0; ch < 2; ++ch)
    {
        doubleLowpass[ch].setLowPass (currentSampleRate, 7500.0, 0.7071);
        slapLowpass[ch].setLowPass   (currentSampleRate, 2600.0, 0.7071);
        slapHighpass[ch].setHighPass (currentSampleRate, 220.0,  0.7071);
    }

    // Dry vocal envelope follower constants for Space auto-ducking
    duckAttackC  = static_cast<float> (std::exp (-1.0 / (0.008 * currentSampleRate)));
    duckReleaseC = static_cast<float> (std::exp (-1.0 / (0.240 * currentSampleRate)));

    updateFilterCoefficients (cleanSmoothed.getCurrentValue(), airSmoothed.getCurrentValue());
    resetDspState();
}

void NachtvoxAudioProcessor::releaseResources()
{
    resetDspState();
    dryBuffer.setSize (0, 0);
    spaceBuffer.setSize (0, 0);
}

void NachtvoxAudioProcessor::resetDspState() noexcept
{
    for (size_t ch = 0; ch < 2; ++ch)
    {
        hpfFilters[ch].reset();
        mudFilters[ch].reset();
        presenceFilters[ch].reset();
        airShelfFilters[ch].reset();
        doubleLowpass[ch].reset();
        slapLowpass[ch].reset();
        slapHighpass[ch].reset();
    }

    oversampler.reset();
    preEmphState.fill (0.0f);
    deEmphState.fill (0.0f);
    dcBlockXState.fill (0.0f);
    dcBlockYState.fill (0.0f);

    compEnvLinear = 0.0f;
    grSmoothDb    = 0.0f;

    std::fill (doubleBufL.begin(), doubleBufL.end(), 0.0f);
    std::fill (doubleBufR.begin(), doubleBufR.end(), 0.0f);
    doubleWritePos = 0;
    doubleLfoPhase = 0.0;

    std::fill (slapBufL.begin(), slapBufL.end(), 0.0f);
    std::fill (slapBufR.begin(), slapBufR.end(), 0.0f);
    slapWritePos = 0;

    reverb.reset();

    duckEnv = 0.0f;
    prevDuckRaw = 0.0f;
    controlCounter = 0;
}

bool NachtvoxAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& outLayout = layouts.getMainOutputChannelSet();
    const auto& inLayout  = layouts.getMainInputChannelSet();

    if (outLayout != juce::AudioChannelSet::stereo())
        return false;

    return inLayout == juce::AudioChannelSet::mono()
        || inLayout == juce::AudioChannelSet::stereo();
}

//==============================================================================
void NachtvoxAudioProcessor::updateFilterCoefficients (float cleanNorm, float airNorm) noexcept
{
    const double hpfFreq   = 60.0 + static_cast<double> (cleanNorm) * 110.0;   // 60 Hz -> 170 Hz
    const double mudGainDb = -5.5 * static_cast<double> (cleanNorm);           // 0 dB -> -5.5 dB
    const double presGain  = 2.5 * static_cast<double> (airNorm);              // 0 dB -> +2.5 dB
    const double shelfGain = 7.5 * static_cast<double> (airNorm);              // 0 dB -> +7.5 dB

    for (size_t ch = 0; ch < 2; ++ch)
    {
        hpfFilters[ch].setHighPass      (currentSampleRate, hpfFreq, 0.7071);
        mudFilters[ch].setPeak          (currentSampleRate, 290.0,   1.1,    mudGainDb);
        presenceFilters[ch].setPeak     (currentSampleRate, 3200.0,  0.9,    presGain);
        airShelfFilters[ch].setHighShelf (currentSampleRate, 8500.0, 0.7071, shelfGain);
    }
}

float NachtvoxAudioProcessor::softLimit (float sample) noexcept
{
    const float absSample = std::abs (sample);
    if (absSample > kLimiterKnee)
    {
        const float excess  = (absSample - kLimiterKnee) / kLimiterRange;
        const float limited = kLimiterKnee + kLimiterRange * std::tanh (excess);
        return std::copysign (limited, sample);
    }
    return sample;
}

float NachtvoxAudioProcessor::readDelayCubic (const std::vector<float>& delayBuf,
                                              int writePos,
                                              float delaySamples) noexcept
{
    const int bufSize = static_cast<int> (delayBuf.size());
    float readPos = static_cast<float> (writePos) - delaySamples;
    while (readPos < 0.0f)
        readPos += static_cast<float> (bufSize);

    const int i1 = static_cast<int> (readPos) % bufSize;
    const float frac = readPos - std::floor (readPos);

    const int i0 = (i1 - 1 + bufSize) % bufSize;
    const int i2 = (i1 + 1) % bufSize;
    const int i3 = (i1 + 2) % bufSize;

    const float y0 = delayBuf[static_cast<size_t> (i0)];
    const float y1 = delayBuf[static_cast<size_t> (i1)];
    const float y2 = delayBuf[static_cast<size_t> (i2)];
    const float y3 = delayBuf[static_cast<size_t> (i3)];

    // Catmull-Rom cubic Hermite interpolation
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

//==============================================================================
void NachtvoxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    if (numSamples <= 0 || totalNumOutputChannels < 2)
        return;

    // Clear extra output channels beyond stereo
    for (int ch = 2; ch < totalNumOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    // Handle mono-in / stereo-out cleanly by duplicating L to R
    if (totalNumInputChannels == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);
    else if (totalNumInputChannels == 0)
        buffer.clear();

    const float* inL = buffer.getReadPointer (0);
    const float* inR = buffer.getReadPointer (1);

    float inPeakL = 0.0f;
    float inPeakR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        inPeakL = std::max (inPeakL, std::abs (inL[i]));
        inPeakR = std::max (inPeakR, std::abs (inR[i]));
    }
    inputLevelL.store (inPeakL, std::memory_order_relaxed);
    inputLevelR.store (inPeakR, std::memory_order_relaxed);

    const bool bypassed = (bypassParam->load() >= 0.5f);
    if (bypassed)
    {
        if (! wasBypassed)
        {
            resetDspState();
            wasBypassed = true;
        }
        outputLevelL.store (inPeakL, std::memory_order_relaxed);
        outputLevelR.store (inPeakR, std::memory_order_relaxed);
        gainReductionDb.store (0.0f, std::memory_order_relaxed);
        duckAmount.store (0.0f, std::memory_order_relaxed);
        return;
    }

    wasBypassed = false;

    // Set smoother targets once per block
    cleanSmoothed.setTargetValue      (cleanParam->load() * 0.01f);
    driveSmoothed.setTargetValue      (driveParam->load() * 0.01f);
    smashSmoothed.setTargetValue      (smashParam->load() * 0.01f);
    airSmoothed.setTargetValue        (airParam->load() * 0.01f);
    doubleSmoothed.setTargetValue     (doubleFxParam->load() * 0.01f);
    spaceSmoothed.setTargetValue      (spaceParam->load() * 0.01f);
    mixSmoothed.setTargetValue        (mixParam->load() * 0.01f);
    outputGainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (outputDbParam->load()));

    // Process in chunks <= maxPreparedBlockSize so oversampler/scratch buffers never overflow
    int processed = 0;
    while (processed < numSamples)
    {
        const int chunk = std::min (maxPreparedBlockSize, numSamples - processed);
        processSubBlock (buffer, processed, chunk);
        processed += chunk;
    }

    // Measure final output levels
    const float* outL = buffer.getReadPointer (0);
    const float* outR = buffer.getReadPointer (1);
    float outPeakL = 0.0f;
    float outPeakR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        outPeakL = std::max (outPeakL, std::abs (outL[i]));
        outPeakR = std::max (outPeakR, std::abs (outR[i]));
    }
    outputLevelL.store (outPeakL, std::memory_order_relaxed);
    outputLevelR.store (outPeakR, std::memory_order_relaxed);
}

void NachtvoxAudioProcessor::processSubBlock (juce::AudioBuffer<float>& buffer,
                                              int startSample,
                                              int numSamples) noexcept
{
    float* wetL = buffer.getWritePointer (0, startSample);
    float* wetR = buffer.getWritePointer (1, startSample);

    // Copy dry input before any processing
    dryBuffer.copyFrom (0, 0, wetL, numSamples);
    dryBuffer.copyFrom (1, 0, wetR, numSamples);
    const float* dryL = dryBuffer.getReadPointer (0);
    const float* dryR = dryBuffer.getReadPointer (1);

    // -------------------------------------------------------------------------
    // Stage 1: CLEAN (HPF 60..170 Hz + 290 Hz mud dip 0..-5.5 dB, Q 1.1)
    // -------------------------------------------------------------------------
    for (int i = 0; i < numSamples; ++i)
    {
        if (controlCounter == 0)
            updateFilterCoefficients (cleanSmoothed.getCurrentValue(), airSmoothed.getCurrentValue());
        controlCounter = (controlCounter + 1) & (kControlRate - 1);

        // Advance Clean and Air smoothers in lockstep with sample loop
        const float cleanStep = cleanSmoothed.getNextValue();
        const float airStep   = airSmoothed.getNextValue();
        juce::ignoreUnused (cleanStep, airStep);

        wetL[i] = mudFilters[0].processSample (hpfFilters[0].processSample (wetL[i]));
        wetR[i] = mudFilters[1].processSample (hpfFilters[1].processSample (wetR[i]));
    }

    // -------------------------------------------------------------------------
    // Stage 2: DRIVE (2x oversampled asymmetric tube/tape tanh + compensation)
    // -------------------------------------------------------------------------
    const float driveStart = driveSmoothed.getCurrentValue();
    driveSmoothed.skip (numSamples);
    const float driveEnd = driveSmoothed.getCurrentValue();
    const float driveAvg = 0.5f * (driveStart + driveEnd);

    if (driveAvg > 0.0005f)
    {
        // Keep a pre-drive reference in spaceBuffer temporarily for clean drive blend
        spaceBuffer.copyFrom (0, 0, wetL, numSamples);
        spaceBuffer.copyFrom (1, 0, wetR, numSamples);

        float* chPtrs[2] = { wetL, wetR };
        juce::dsp::AudioBlock<float> subBlock (chPtrs, 2, static_cast<size_t> (numSamples));
        auto oversampledBlock = oversampler.processSamplesUp (subBlock);

        const size_t osSamples = oversampledBlock.getNumSamples();
        const float invOsSamples = 1.0f / static_cast<float> (std::max<size_t> (1, osSamples));

        for (size_t ch = 0; ch < 2; ++ch)
        {
            float* osData = oversampledBlock.getChannelPointer (ch);
            float preS  = preEmphState[ch];
            float deS   = deEmphState[ch];

            for (size_t s = 0; s < osSamples; ++s)
            {
                const float t = static_cast<float> (s) * invOsSamples;
                const float drv = driveStart + (driveEnd - driveStart) * t;

                const float x = osData[s];
                // Subtle pre-emphasis before waveshaping
                const float xPre = x + (0.32f * drv) * (x - preS);
                preS = 0.65f * preS + 0.35f * x;

                const float preGain = 1.0f + drv * 4.5f;
                const float bias    = 0.08f * drv;
                const float shaped  = std::tanh (xPre * preGain + bias) - std::tanh (bias);

                // Gentle de-emphasis to keep top-end velvety
                deS = 0.70f * deS + 0.30f * shaped;
                const float xDe = shaped * (1.0f - 0.25f * drv) + deS * (0.25f * drv);

                // Loudness compensation
                const float comp = 1.0f / (1.0f + drv * 2.45f);
                osData[s] = xDe * comp;
            }

            preEmphState[ch] = preS;
            deEmphState[ch]  = deS;
        }

        oversampler.processSamplesDown (subBlock);

        const float* preDriveL = spaceBuffer.getReadPointer (0);
        const float* preDriveR = spaceBuffer.getReadPointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (std::max (1, numSamples));
            const float drv = driveStart + (driveEnd - driveStart) * t;

            // Gentle DC blocker on downsampled saturated path
            const float outL = wetL[i] - dcBlockXState[0] + dcBlockCoeff * dcBlockYState[0];
            dcBlockXState[0] = wetL[i];
            dcBlockYState[0] = outL;

            const float outR = wetR[i] - dcBlockXState[1] + dcBlockCoeff * dcBlockYState[1];
            dcBlockXState[1] = wetR[i];
            dcBlockYState[1] = outR;

            wetL[i] = preDriveL[i] + drv * (outL - preDriveL[i]);
            wetR[i] = preDriveR[i] + drv * (outR - preDriveR[i]);
        }
    }
    else
    {
        preEmphState.fill (0.0f);
        deEmphState.fill (0.0f);
        dcBlockXState.fill (0.0f);
        dcBlockYState.fill (0.0f);
    }

    // -------------------------------------------------------------------------
    // Stage 3: SMASH (stereo-linked soft-knee vocal compressor + auto makeup)
    // -------------------------------------------------------------------------
    float blockPeakGrDb = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float smash = smashSmoothed.getNextValue();

        const float ratio    = 1.0f + smash * 5.0f;              // 1:1 -> 6:1
        const float threshDb = -8.0f - smash * 18.0f;            // -8 dB -> -26 dB
        const float kneeDb   = 6.0f;
        const float halfKnee = kneeDb * 0.5f;
        const float atkMs    = 12.0f - smash * 4.0f;             // 12 ms -> 8 ms
        const float relMs    = 90.0f + smash * 70.0f;            // 90 ms -> 160 ms

        const float atkCoeff = std::exp (-1.0f / (atkMs * 0.001f * static_cast<float> (currentSampleRate)));
        const float relCoeff = std::exp (-1.0f / (relMs * 0.001f * static_cast<float> (currentSampleRate)));

        const float detector = std::max (std::abs (wetL[i]), std::abs (wetR[i]));
        const float coeff = (detector > compEnvLinear) ? atkCoeff : relCoeff;
        compEnvLinear = coeff * compEnvLinear + (1.0f - coeff) * detector;

        const float envDb = juce::Decibels::gainToDecibels (std::max (compEnvLinear, kMinSafeLevel));
        const float overshoot = envDb - threshDb;

        float grDb = 0.0f;
        if (smash > 0.001f)
        {
            const float slope = 1.0f - (1.0f / ratio);
            if (overshoot > -halfKnee && overshoot < halfKnee)
            {
                const float x = overshoot + halfKnee;
                grDb = slope * (x * x) / (2.0f * kneeDb);
            }
            else if (overshoot >= halfKnee)
            {
                grDb = slope * overshoot;
            }
        }

        // Gentle musical auto makeup gain
        const float makeupDb = (-threshDb - 8.0f) * (1.0f - 1.0f / ratio) * 0.42f;
        const float gainLin  = juce::Decibels::decibelsToGain (makeupDb - grDb);

        wetL[i] *= gainLin;
        wetR[i] *= gainLin;

        blockPeakGrDb = std::max (blockPeakGrDb, grDb);
    }

    grSmoothDb = (blockPeakGrDb > grSmoothDb)
                     ? (0.35f * grSmoothDb + 0.65f * blockPeakGrDb)
                     : (0.85f * grSmoothDb + 0.15f * blockPeakGrDb);
    gainReductionDb.store (std::max (0.0f, grSmoothDb), std::memory_order_relaxed);

    // -------------------------------------------------------------------------
    // Stage 4: AIR (3.2 kHz presence bump + 8.5 kHz silky high-shelf)
    // -------------------------------------------------------------------------
    for (int i = 0; i < numSamples; ++i)
    {
        wetL[i] = airShelfFilters[0].processSample (presenceFilters[0].processSample (wetL[i]));
        wetR[i] = airShelfFilters[1].processSample (presenceFilters[1].processSample (wetR[i]));
    }

    // -------------------------------------------------------------------------
    // Stage 5: DOUBLE_FX (stereo modulated short delay 7-19 ms, opposing LFOs)
    // -------------------------------------------------------------------------
    const int doubleBufSize = static_cast<int> (doubleBufL.size());
    const double lfoInc = juce::MathConstants<double>::twoPi * static_cast<double> (kDoubleLfoHz) / currentSampleRate;
    const float srMs = static_cast<float> (currentSampleRate * 0.001);

    for (int i = 0; i < numSamples; ++i)
    {
        const float dbl = doubleSmoothed.getNextValue();

        const float dryInL = wetL[i];
        const float dryInR = wetR[i];

        doubleBufL[static_cast<size_t> (doubleWritePos)] = dryInL;
        doubleBufR[static_cast<size_t> (doubleWritePos)] = dryInR;

        const float lfoL = static_cast<float> (std::sin (doubleLfoPhase));
        const float lfoR = -lfoL; // exact 180-degree opposing phase for wide stereo double

        // L sweeps 7.0..16.0 ms, R sweeps 10.0..19.0 ms (subtle Haas offset)
        const float delayMsL = 11.5f + 4.5f * lfoL;
        const float delayMsR = 14.5f + 4.5f * lfoR;

        float dblOutL = readDelayCubic (doubleBufL, doubleWritePos, delayMsL * srMs);
        float dblOutR = readDelayCubic (doubleBufR, doubleWritePos, delayMsR * srMs);

        // Gently darken double so lead vocal stays focused
        dblOutL = doubleLowpass[0].processSample (dblOutL);
        dblOutR = doubleLowpass[1].processSample (dblOutR);

        // Blend doubled stereo image with slight dry trim for balanced level
        const float dryTrim = 1.0f - dbl * 0.14f;
        const float dblGain = dbl * 0.56f;
        wetL[i] = dryInL * dryTrim + dblOutL * dblGain;
        wetR[i] = dryInR * dryTrim + dblOutR * dblGain;

        doubleWritePos = (doubleWritePos + 1) % doubleBufSize;
        doubleLfoPhase += lfoInc;
        if (doubleLfoPhase >= juce::MathConstants<double>::twoPi)
            doubleLfoPhase -= juce::MathConstants<double>::twoPi;
    }

    // -------------------------------------------------------------------------
    // Stage 6: SPACE (dark slap-delay 185/255 ms -> Reverb, auto-ducked by dry)
    // -------------------------------------------------------------------------
    const int slapBufSize = static_cast<int> (slapBufL.size());
    const float slapSamplesL = kSlapDelayMsL * srMs;
    const float slapSamplesR = kSlapDelayMsR * srMs;

    float* spL = spaceBuffer.getWritePointer (0);
    float* spR = spaceBuffer.getWritePointer (1);

    const float spaceTargetStart = spaceSmoothed.getCurrentValue();

    // Update reverb parameters only when Space moved appreciably
    if (std::abs (spaceTargetStart - lastReverbSpace) > 0.005f)
    {
        reverbParams.roomSize   = 0.45f + spaceTargetStart * 0.42f;
        reverbParams.damping    = 0.62f - spaceTargetStart * 0.14f;
        reverbParams.wetLevel   = 0.65f;
        reverbParams.dryLevel   = 0.35f;
        reverbParams.width      = 1.0f;
        reverbParams.freezeMode = 0.0f;
        reverb.setParameters (reverbParams);
        lastReverbSpace = spaceTargetStart;
    }

    float lastDuckRaw = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float space = spaceSmoothed.getNextValue();

        // Envelope follower on the untouched dry vocal
        const float dryDet = std::max (std::abs (dryL[i]), std::abs (dryR[i]));
        const float envCoeff = (dryDet > duckEnv) ? duckAttackC : duckReleaseC;
        duckEnv = envCoeff * duckEnv + (1.0f - envCoeff) * dryDet;

        const float duckRaw = std::clamp ((duckEnv - 0.015f) / 0.14f, 0.0f, 1.0f);
        lastDuckRaw = duckRaw;

        const float delayTapL = readDelayCubic (slapBufL, slapWritePos, slapSamplesL);
        const float delayTapR = readDelayCubic (slapBufR, slapWritePos, slapSamplesR);

        // Darken & clear sub from feedback path
        const float filtL = slapLowpass[0].processSample (slapHighpass[0].processSample (delayTapL));
        const float filtR = slapLowpass[1].processSample (slapHighpass[1].processSample (delayTapR));

        const float feedback = 0.26f + space * 0.24f; // 0.26 -> 0.50
        // Subtle ping-pong cross-feedback for wide cloud depth
        slapBufL[static_cast<size_t> (slapWritePos)] = wetL[i] + feedback * (0.75f * filtL + 0.25f * filtR);
        slapBufR[static_cast<size_t> (slapWritePos)] = wetR[i] + feedback * (0.75f * filtR + 0.25f * filtL);
        slapWritePos = (slapWritePos + 1) % slapBufSize;

        // Feed filtered slap-delay + touch of direct vocal into reverb tank
        spL[i] = filtL * 0.78f + wetL[i] * 0.22f;
        spR[i] = filtR * 0.78f + wetR[i] * 0.22f;
    }

    duckAmount.store (lastDuckRaw, std::memory_order_relaxed);

    {
        float* spPtrs[2] = { spL, spR };
        juce::dsp::AudioBlock<float> spaceBlock (spPtrs, 2, static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> spaceContext (spaceBlock);
        reverb.process (spaceContext);
    }

    // Apply smoothly ramped ducking + space amount, global parallel mix, output trim & limiter
    const float spaceEnd = spaceSmoothed.getCurrentValue();
    const float duckStart = prevDuckRaw;
    prevDuckRaw = lastDuckRaw;
    const float invN = 1.0f / static_cast<float> (std::max (1, numSamples));

    for (int i = 0; i < numSamples; ++i)
    {
        const float t = static_cast<float> (i) * invN;
        const float space = spaceTargetStart + (spaceEnd - spaceTargetStart) * t;
        const float duck = duckStart + (lastDuckRaw - duckStart) * t;
        const float duckGain = 1.0f - 0.72f * duck;
        const float spaceReturn = space * 0.78f * duckGain;

        const float procL = wetL[i] + spL[i] * spaceReturn;
        const float procR = wetR[i] + spR[i] * spaceReturn;

        // ---------------------------------------------------------------------
        // Stage 7: MIX (global parallel dry/wet crossfade)
        // ---------------------------------------------------------------------
        const float mix = mixSmoothed.getNextValue();
        const float mixedL = dryL[i] + mix * (procL - dryL[i]);
        const float mixedR = dryR[i] + mix * (procR - dryR[i]);

        // ---------------------------------------------------------------------
        // Stage 8: OUTPUT_DB trim + gentle tanh safety soft-limiter above 0.96
        // ---------------------------------------------------------------------
        const float outGain = outputGainSmoothed.getNextValue();
        wetL[i] = softLimit (mixedL * outGain);
        wetR[i] = softLimit (mixedR * outGain);
    }
}

//==============================================================================
bool NachtvoxAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* NachtvoxAudioProcessor::createEditor()
{
    return new NachtvoxAudioProcessorEditor (*this);
}

//==============================================================================
void NachtvoxAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        xml->setAttribute ("presetIndex", currentPresetIndex);
        copyXmlToBinary (*xml, destData);
    }
}

void NachtvoxAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        currentPresetIndex = juce::jlimit (0, kNumPresets - 1, xmlState->getIntAttribute ("presetIndex", 0));
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NachtvoxAudioProcessor();
}
