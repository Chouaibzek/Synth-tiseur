#pragma once

#include "portaudio.h"
#include <vector>
#include <functional>
#include <iostream>
#include <atomic>

// Types de formes d'onde
enum class Waveform {
    SINE,
    SQUARE,
    SAW
};

class AudioGenerator {
public:
    AudioGenerator();
    ~AudioGenerator();

    bool init();
    void close();

    // Contrôles audio
    void setFrequency(float freq);
    void setVolume(float vol);
    float getFrequency() const { return frequency; }
    float getVolume() const { return volume; }

    // Contrôles des oscillateurs
    void setOsc1Waveform(Waveform waveform) { osc1Waveform = waveform; }
    Waveform getOsc1Waveform() const { return osc1Waveform; }
    void setOsc1Enabled(bool enabled) { osc1Enabled = enabled; }
    void setOsc1FrequencyOffset(float offset) { osc1FrequencyOffset = offset; }
    float getOsc1FrequencyOffset() const { return osc1FrequencyOffset; }
    void setOsc2Enabled(bool enabled) { osc2Enabled = enabled; }
    void setOsc2Detune(float detune) { osc2Detune = detune; }
    float getOsc2Detune() const { return osc2Detune; }
    bool isOsc1Enabled() const { return osc1Enabled; }
    bool isOsc2Enabled() const { return osc2Enabled; }

    // Audio callback function
    static int process(const void* inputBuffer, void* outputBuffer,
                      unsigned long framesPerBuffer,
                      const PaStreamCallbackTimeInfo* timeInfo,
                      PaStreamCallbackFlags statusFlags,
                      void* userData);

private:
    PaStream* stream;
    bool initialized;
    
    // Paramètres audio
    std::atomic<float> frequency;
    std::atomic<float> volume;
    std::atomic<float> phase1;
    std::atomic<float> phase2;
    std::atomic<bool> osc1Enabled;
    std::atomic<bool> osc2Enabled;
    std::atomic<float> osc2Detune;  // Détune de l'oscillateur 2 en Hz
    std::atomic<Waveform> osc1Waveform;
    std::atomic<float> osc1FrequencyOffset;  // Décalage de fréquence pour OSC1

    // Sample rate and buffer settings
    static constexpr unsigned int SAMPLE_RATE = 44100;
    static constexpr unsigned int FRAMES_PER_BUFFER = 256;
    static constexpr unsigned int NUM_CHANNELS = 2;
};
