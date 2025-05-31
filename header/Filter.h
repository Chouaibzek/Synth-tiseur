#pragma once
#include <atomic>
#include <mutex>
#include <vector>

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
    
    // Paramètres internes du filtre
    float a0, a1, a2;
    float b1, b2;
    
    // État du filtre par canal
    struct FilterState {
        float x1, x2;  // Entrées précédentes
        float y1, y2;  // Sorties précédentes
        
        FilterState() : x1(0), x2(0), y1(0), y2(0) {}
    };
    
    std::vector<FilterState> states;  // Un état par canal
    
    // Mutex pour protéger les opérations sur les états
    mutable std::mutex stateMutex;
    
    void updateCoefficients(float sampleRate);
    void ensureChannelCapacity(size_t numChannels);
};
