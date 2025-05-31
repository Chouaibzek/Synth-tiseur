#pragma once
#include <cmath>
#include <atomic>

enum class Waveform {
    SINE,
    SQUARE,
    SAW
};

class Oscillator {
public:
    Oscillator();
    
    // Paramètres
    void setFrequency(float freq);
    void setDetune(float detune);
    void setWaveform(Waveform waveform);
    void setEnabled(bool enabled);
    
    // Getters
    float getFrequency() const { return frequency; }
    float getDetune() const { return detune; }
    Waveform getWaveform() const { return waveform; }
    bool isEnabled() const { return enabled; }
    
    // Traitement audio
    void processBuffer(float* buffer, size_t numFrames, float sampleRate);
    
private:
    std::atomic<float> frequency;
    std::atomic<float> detune;
    std::atomic<Waveform> waveform;
    std::atomic<bool> enabled;
    float phase;
    
    // Fonctions de génération
    float generateSine(float phase);
    float generateSquare(float phase);
    float generateSaw(float phase);
};
