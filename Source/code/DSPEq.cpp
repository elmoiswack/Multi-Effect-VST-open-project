#include "PluginProcessor.hpp"
#include <cmath>


void AudioPluginAudioProcessor::computeLowCutCoefficients(BiquadParameters& parameters, float lowFreq) {
	float w0 = 2.f * static_cast<float>(M_PI * (lowFreq / this->currentSampleRate));
	float cosw  = std::cos(w0);
	float alpha = std::sin(w0) / (2 * (1 / static_cast<float>(std::sqrt(2))));
	float a0 = 1 + alpha;

	parameters.a1 = (-2 * cosw) / a0;
	parameters.a2 = (1 - alpha) / a0;
	parameters.b0 = ((1 + cosw) / 2) / a0;
	parameters.b1 = -(1 + cosw) / a0;
	parameters.b2 = ((1 + cosw) / 2) / a0;
}

void AudioPluginAudioProcessor::computeHighCutCoefficients(BiquadParameters& parameters, float highFreq) {
	float w0 = 2.f * static_cast<float>(M_PI * (highFreq / this->currentSampleRate));
	float cosw  = std::cos(w0);
	float alpha = std::sin(w0) / (2 * (1 / static_cast<float>(std::sqrt(2))));
	float a0 = 1 + alpha;

	parameters.a1 = (-2 * cosw) / a0;
	parameters.a2 = (1 - alpha) / a0;
	parameters.b0 = ((1 - cosw) / 2) / a0;
	parameters.b1 = (1 - cosw) / a0;
	parameters.b2 = ((1 - cosw) / 2) / a0;
}

void AudioPluginAudioProcessor::updateEQCoefficients() {
    auto& apvts = this->getAPVTS();

    float lowFreq  = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("eq.low.frequency"))->get();
    float highFreq = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("eq.high.frequency"))->get();

	this->computeLowCutCoefficients(this->lowCutParameters, lowFreq);
	this->computeHighCutCoefficients(this->highCutParameters, highFreq);

    int lowIdx  = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("eq.low.slope"))->getIndex();
    int highIdx = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("eq.high.slope"))->getIndex();

    this->lowCutSlopes  = juce::jlimit(1, maxSlopes, lowIdx + 1);
    this->highCutSlopes = juce::jlimit(1, maxSlopes, highIdx + 1);
}

float AudioPluginAudioProcessor::calculateOutput(float x, BiquadParameters& parameters, BiquadState& state) {
    float y = parameters.b0 * x + state.s1;
    state.s1 = parameters.b1 * x - parameters.a1 * y + state.s2;
    state.s2 = parameters.b2 * x - parameters.a2 * y;
    return y;
}

void AudioPluginAudioProcessor::myFFT(std::vector<float>& currentBuffer, std::vector<float>& result, std::size_t size) {
    if (size == 1)
        return ;

    std::vector<float> even(size/2);
    std::vector<float> odd(size/2);

    for (std::size_t i = 0; i < size; i++) {
        
    }
}

void AudioPluginAudioProcessor::computeFFTBuffer(float* buffer, std::vector<float>& fftResult, int numSamples) {
    this->fftFinished = false;

    std::vector<float> copyBuffer = {};

    for (std::size_t i = 0; i < numSamples; i++) 
        copyBuffer.push_back(buffer[i]);
    


    this->fftFinished = true;
}

std::vector<float> AudioPluginAudioProcessor::fetchFFTResult() {
    std::vector<float> resultingFFT = {};

    for (std::size_t i = 0; i < this->fftResult[0].size(); i++) {
        resultingFFT.push_back(std::max(this->fftResult[0][i], this->fftResult[1][i]));
    }

    return resultingFFT;
}

bool AudioPluginAudioProcessor::isFFTDone() {
    return this->fftFinished;
}

void AudioPluginAudioProcessor::useEQ(float* buffer, int numSamples, int channel, std::vector<float>& fftResult) {
    for (int i = 0; i < numSamples; i++) {
        float bufferSample = buffer[i];

        for (int index = 0; index < this->lowCutSlopes; index++)
            bufferSample = calculateOutput(bufferSample, this->lowCutParameters, this->lowCutState[channel][index]);

        for (int index = 0; index < this->highCutSlopes; index++)
            bufferSample = calculateOutput(bufferSample, this->highCutParameters, this->highCutState[channel][index]);

        buffer[i] = bufferSample;
    }
    this->computeFFTBuffer(buffer, fftResult, numSamples);
}

void AudioPluginAudioProcessor::resetEQState(int numSamples) {
    for (int channel = 0; channel < maxChannels; channel++) {
        for (int s = 0; s < maxSlopes; s++) {
            this->lowCutState[channel][s] = BiquadState{};
            this->highCutState[channel][s] = BiquadState{};
        }
    }

    this->fftResult.clear();
    this->fftResult.reserve(2);
    for (std::size_t i = 0; i < numSamples; i++) {
        this->fftResult[0][i] = 0.0f;
        this->fftResult[1][i] = 0.0f;
    }
}

