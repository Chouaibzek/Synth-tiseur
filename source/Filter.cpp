#include "../header/Filter.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Filter::Filter()
    : cutoff(20000.0f)
    , resonance(0.0f)
    , filterCoeff(1.0f)
    , filterFeedback(0.0f)
    , currentNumChannels(0)
    , lastSample(nullptr)
    , lastOutput(nullptr) {
}

void Filter::ensureChannelCapacity(size_t numChannels) {
    if (numChannels > currentNumChannels) {
        delete[] lastSample;
        delete[] lastOutput;
        
        lastSample = new float[numChannels]();  // Initialize to 0
        lastOutput = new float[numChannels]();  // Initialize to 0
        currentNumChannels = numChannels;
    }
}

void Filter::setCutoff(float frequency) {
    if (frequency >= 20.0f && frequency <= 20000.0f) {
        cutoff = frequency;
    }
}

void Filter::setResonance(float res) {
    if (res >= 0.0f && res <= 1.0f) {
        resonance = res;
    }
}

void Filter::updateCoefficients(float sampleRate) {
    float dt = 1.0f / sampleRate;
    float tau = 1.0f / (2.0f * M_PI * cutoff);
    filterCoeff = dt / (tau + dt);
    filterFeedback = resonance * (1.0f - filterCoeff);
}

void Filter::processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate) {
    ensureChannelCapacity(numChannels);
    updateCoefficients(sampleRate);
    
    for (size_t frame = 0; frame < numFrames; ++frame) {
        for (size_t channel = 0; channel < numChannels; ++channel) {
            size_t index = frame * numChannels + channel;
            
            float input = buffer[index] + filterFeedback * (lastOutput[channel] - lastSample[channel]);
            lastSample[channel] += filterCoeff * (input - lastSample[channel]);
            lastOutput[channel] = lastSample[channel];
            buffer[index] = lastSample[channel];
        }
    }
}

Filter::~Filter() {
    delete[] lastSample;
    delete[] lastOutput;
}
