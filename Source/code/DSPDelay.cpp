#include "PluginProcessor.hpp"

void AudioPluginAudioProcessor::copyBufferIntoCirc(const float* buffer, int channel, int numSamples) {
	int delayBufferLenght = this->delayCircBuffer.getNumSamples();
	
	float gain = 0.8f; //need to fetch from apvts

	if (delayBufferLenght > numSamples + this->delayWriterPos) {
		this->delayCircBuffer.copyFromWithRamp(channel, this->delayWriterPos, buffer, numSamples, gain, gain); 
	} else {
		int bufferRemaining = delayBufferLenght - this->delayWriterPos;

		this->delayCircBuffer.copyFromWithRamp(channel, this->delayWriterPos, buffer, bufferRemaining, gain, gain);
		this->delayCircBuffer.copyFromWithRamp(channel, 0, buffer, numSamples - bufferRemaining, gain, gain);
	}
}

void AudioPluginAudioProcessor::useDelay(juce::AudioBuffer<float>& buffer, int channel) {
	int numSamples = buffer.getNumSamples();

    this->copyBufferIntoCirc(buffer.getReadPointer(channel), channel, numSamples);

	int readPos = this->delayWriterPos - static_cast<int>(getSampleRate() * 0.5); //0.5 is delay time
	if (readPos < 0) 
		readPos += this->delayBufferSize;

	float gain = 0.8f; // need to fetch from apvts

	if (readPos + numSamples < delayBufferSize) {
		buffer.addFromWithRamp(channel, 0, this->delayCircBuffer.getReadPointer(channel, readPos), numSamples, gain, gain);
	} else {
		int numSamplesToEnd = this->delayBufferSize - readPos;
		buffer.addFromWithRamp(channel, 0, this->delayCircBuffer.getReadPointer(channel, readPos), numSamplesToEnd, gain, gain);
		
		int numSamplesAtStart = numSamples - numSamplesToEnd;
		buffer.addFromWithRamp(channel, numSamplesToEnd, this->delayCircBuffer.getReadPointer(channel, 0), numSamplesAtStart, gain, gain);
	}

    this->copyBufferIntoCirc(buffer.getReadPointer(channel), channel, numSamples);
}

void AudioPluginAudioProcessor::updateDelayWriterPos(int numSamples) {
	this->delayWriterPos += numSamples;
	this->delayWriterPos %= this->delayCircBuffer.getNumSamples();
}

void AudioPluginAudioProcessor::resetDelayState(double sampleRate, int samplesPerBlock) {
	this->delayBufferSize = static_cast<int>(sampleRate * 0.5) + samplesPerBlock; //0.5 is delay time
	this->delayWriterPos = 0;
	
	this->delayCircBuffer.setSize(getTotalNumInputChannels(), delayBufferSize, false, false);
	this->delayCircBuffer.clear();
}
