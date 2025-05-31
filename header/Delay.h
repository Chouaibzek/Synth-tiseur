#pragma once
#include <atomic>
#include <vector>

class Delay {
public:
    Delay();
    ~Delay();

    // Paramètres
    void setDelayTime(float seconds);  // [0.1 - 2.0] secondes
    void setMix(float mix);            // [0 - 1]
    
    // Getters
    float getDelayTime() const { return delayTime.load(); }
    float getMix() const { return mix.load(); }
    
    // Traitement
    void processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate);
    
private:
    std::atomic<float> delayTime;  // En secondes
    std::atomic<float> mix;        // [0-1]
    
    std::vector<float> delayBuffer;  // Buffer circulaire pour le delay
    size_t readPos;                  // Position de lecture dans le buffer
    size_t writePos;                 // Position d'écriture dans le buffer
    size_t bufferSize;              // Taille du buffer circulaire
    double currentTimeInSeconds;    // Temps courant basé sur les samples
    
    void ensureBufferSize(size_t size);
    size_t calculateDelayLength(float sampleRate) const;
};
