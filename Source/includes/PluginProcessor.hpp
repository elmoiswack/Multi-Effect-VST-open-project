#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.hpp"
#include <complex.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

enum class ProcessingIndex {
    REVERB,
    DISTORTION,
    DELAY,
    CHORUS,
    EQ,
    NONE
};

struct BiquadParameters {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
};

struct BiquadState {
    float s1 = 0.0f, s2 = 0.0f;
};

static constexpr int maxChannels = 2;
static constexpr int maxSlopes = 4;

//==============================================================================
class AudioPluginAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    AudioPluginAudioProcessor();
    ~AudioPluginAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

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

    juce::AudioProcessorValueTreeState&  getAPVTS();

    void initActiveChain();

/////////////////////Delay Functions////////////////
    void useDelay(juce::AudioSampleBuffer& buffer, int channel);
    void copyBufferIntoCirc(const float* buffer, int channel, int numSamples);
    void updateDelayWriterPos(int numSamples);
    void resetDelayState(double sampleRate, int samplesPerBlock);

/////////////////////EQ Functions////////////////
    void computeLowCutCoefficients(BiquadParameters& params, float lowFreq);
    void computeHighCutCoefficients(BiquadParameters& params, float highFreq);
    void updateEQCoefficients();
    float calculateOutput(float x, BiquadParameters& parameters, BiquadState& state);
    void useEQ(float* buffer, int numSamples, int channel,  std::vector<std::complex<float>>& fftResult);
    void resetEQState(int numSamples);

    void computeFFTBuffer(float* buffer, std::vector<std::complex<float>>& fftResult, int numSamples);
    void myFFT(std::vector<std::complex<float>>& currentBuffer, std::vector<std::complex<float>>& result, std::size_t size);
    std::vector<float> fetchFFTResult();
    bool isFFTDone();

private:
    //==============================================================================
    Parameters params{ *this };
    double currentSampleRate;
    std::array<ProcessingIndex, 5> activeChain;

/////////////////////Delay Params///////////////////
    juce::AudioSampleBuffer delayCircBuffer;
    int delayBufferSize;
    int delayWriterPos;
    
/////////////////////EQ Params///////////////////
    BiquadParameters lowCutParameters;
    BiquadParameters highCutParameters;
    BiquadState  lowCutState[maxChannels][maxSlopes];
    BiquadState  highCutState[maxChannels][maxSlopes];
    int lowCutSlopes  = 1;
    int highCutSlopes = 1;
    
    std::vector<std::vector<std::complex<float>>> fftResult;
    bool fftFinished;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessor)
};