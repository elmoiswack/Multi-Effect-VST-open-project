#include "PluginProcessor.hpp"

void AudioPluginAudioProcessor::copyBufferIntoCirc(float* buffer, int channel, int numSamples) {
	int delayBufferLenght = this->delayCircBuffer.getNumSamples();
	
	if (delayBufferLenght > numSamples + this->delayWriterPos) {
		this->delayCircBuffer.copyFromWithRamp(channel, this->delayWriterPos, buffer, numSamples, 0.8, 0.8);
	} else {
		int bufferRemaining = delayBufferLenght - this->delayWriterPos;

		this->delayCircBuffer.copyFromWithRamp(channel, this->delayWriterPos, buffer, bufferRemaining, 0.8, 0.8);
		this->delayCircBuffer.copyFromWithRamp(channel, 0, buffer, numSamples - bufferRemaining, 0.8, 0.8);
	}

	this->delayWriterPos += numSamples;
	this->delayWriterPos %= delayBufferLenght;
}

void AudioPluginAudioProcessor::useDelay(float* buffer, int channel, int numSamples) {
    this->copyBufferIntoCirc(buffer, channel, numSamples);
}

void AudioPluginAudioProcessor::resetDelayState(double sampleRate, int samplesPerBlock) {
	this->delayBufferSize = 2.0 * (samplesPerBlock + sampleRate);
	this->delayWriterPos = 0;
	
	this->delayCircBuffer.setSize(getTotalNumInputChannels(), delayBufferSize, false, false);
	this->delayCircBuffer.clear();
}
