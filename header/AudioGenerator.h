#pragma once

#include "portaudio.h"
#include <vector>
#include <functional>
#include <iostream>
#include <atomic>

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
    void setOsc1Enabled(bool enabled) { osc1Enabled = enabled; }
    void setOsc2Enabled(bool enabled) { osc2Enabled = enabled; }
    void setOsc2Detune(float detune) { osc2Detune = detune; }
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
    
    // Sample rate and buffer settings
    static constexpr unsigned int SAMPLE_RATE = 44100;
    static constexpr unsigned int FRAMES_PER_BUFFER = 256;
    static constexpr unsigned int NUM_CHANNELS = 2;
};
