#include "../header/Filter.h"
#include <cmath>
#include <mutex>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct FilterState {
    float x1, x2, y1, y2;
};

Filter::Filter()
    : cutoff(20000.0f)
    , resonance(0.0f)
    , a0(1.0f), a1(0.0f), a2(0.0f)
    , b1(0.0f), b2(0.0f)
    , stateMutex()
    , states() {
}

void Filter::ensureChannelCapacity(size_t numChannels) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if (states.size() < numChannels) {
        states.resize(numChannels);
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
    // Calcul des paramètres internes selon les spécifications
    float q = 0.5f / (1.0f - resonance);
    float omega = 2.0f * M_PI * cutoff / sampleRate;
    float alpha = std::sin(omega) / (2.0f * q);
    float cosw = std::cos(omega);
    float norm = 1.0f / (1.0f + alpha);
    
    a0 = (1.0f - cosw) * 0.5f * norm;
    a1 = (1.0f - cosw) * norm;
    a2 = (1.0f - cosw) * 0.5f * norm;
    b1 = -2.0f * cosw * norm;
    b2 = (1.0f - alpha) * norm;
}

void Filter::processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate) {
    ensureChannelCapacity(numChannels);
    updateCoefficients(sampleRate);
    
    std::lock_guard<std::mutex> lock(stateMutex);
    
    for (size_t frame = 0; frame < numFrames; ++frame) {
        for (size_t channel = 0; channel < numChannels; ++channel) {
            size_t index = frame * numChannels + channel;
            FilterState& state = states[channel];
            
            float input = buffer[index];
            float output = a0 * input + a1 * state.x1 + a2 * state.x2 - 
                         b1 * state.y1 - b2 * state.y2;
            
            // Mise à jour des états
            state.x2 = state.x1;
            state.x1 = input;
            state.y2 = state.y1;
            state.y1 = output;
            
            buffer[index] = output;
        }
    }
}

Filter::~Filter() {
    // Destruction des états
    states.clear();
}
