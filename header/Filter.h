#pragma once
#include <atomic>

class Filter {
public:
    Filter();
    ~Filter();  // Ajout du destructeur
    
    // Paramètres
    void setCutoff(float frequency);
    void setResonance(float resonance);
    
    // Getters
    float getCutoff() const { return cutoff; }
    float getResonance() const { return resonance; }
    
    // Traitement
    void processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate);
    
private:
    std::atomic<float> cutoff;
    std::atomic<float> resonance;
    float* lastSample;    // Un par canal
    float* lastOutput;    // Un par canal
    float filterCoeff;
    float filterFeedback;
    size_t currentNumChannels;
    
    void updateCoefficients(float sampleRate);
    void ensureChannelCapacity(size_t numChannels);
};
