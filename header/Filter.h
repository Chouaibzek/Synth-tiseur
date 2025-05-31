#pragma once
#include <atomic>
#include <mutex>

class Filter {
public:
    Filter();
    ~Filter();  // Ajout du destructeur
    
    // Paramètres
    void setCutoff(float frequency);
    void setResonance(float resonance);
    
    // Getters
    float getCutoff() const { return cutoff.load(); }
    float getResonance() const { return resonance.load(); }
    
    // Traitement
    void processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate);
    
private:
    std::atomic<float> cutoff;
    std::atomic<float> resonance;
    std::atomic<float> filterCoeff;
    std::atomic<float> filterFeedback;
    
    float* lastSample;    // Un par canal
    float* lastOutput;    // Un par canal
    size_t currentNumChannels;
    
    // Mutex pour protéger les opérations sur les tableaux
    mutable std::mutex bufferMutex;
    
    void updateCoefficients(float sampleRate);
    void ensureChannelCapacity(size_t numChannels);
};
