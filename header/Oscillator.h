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
    float getFrequency() const { return frequency.load(); }
    
    void setFrequencyOffset(float offset);
    float getFrequencyOffset() const { return frequencyOffset.load(); }
    
    void setWaveform(Waveform wf);
    Waveform getWaveform() const { return waveform.load(); }
    
    void setEnabled(bool en);
    bool isEnabled() const { return enabled.load(); }
    
    void setNoteOn(bool on);  // Nouveau : contrôle l'état de la note
    bool isNoteOn() const { return noteOn.load(); }
    
    // Traitement audio
    void processBuffer(float* buffer, size_t numFrames, float sampleRate);
    
private:
    std::atomic<float> frequency;
    std::atomic<float> frequencyOffset;  // Nouveau : offset de fréquence en Hz
    std::atomic<Waveform> waveform;
    std::atomic<bool> enabled;
    std::atomic<bool> noteOn;  // Nouveau : état de la note
    std::atomic<float> phase;  // Protection de la phase
    
    // Fonctions de génération
    float generateSine(float phase);
    float generateSquare(float phase);
    float generateSaw(float phase);
};
