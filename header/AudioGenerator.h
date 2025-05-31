#pragma once

#include "portaudio.h"
#include <vector>
#include <functional>
#include <iostream>
#include <atomic>
#include <chrono>
#include <optional>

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
    void setOsc1Enabled(bool enabled) { 
        if (!osc1Enabled && enabled) {
            noteStartTime = std::chrono::steady_clock::now();
            noteReleaseTime = std::nullopt;
        } else if (osc1Enabled && !enabled) {
            noteReleaseTime = std::chrono::steady_clock::now();
        }
        osc1Enabled = enabled; 
    }
    void setOsc1FrequencyOffset(float offset) { osc1FrequencyOffset = offset; }
    float getOsc1FrequencyOffset() const { return osc1FrequencyOffset; }
    void setOsc2Enabled(bool enabled) { 
        if (!osc2Enabled && enabled) {
            if (!osc1Enabled) {
                noteStartTime = std::chrono::steady_clock::now();
                noteReleaseTime = std::nullopt;
            }
        } else if (osc2Enabled && !enabled && !osc1Enabled) {
            noteReleaseTime = std::chrono::steady_clock::now();
        }
        osc2Enabled = enabled; 
    }
    void setOsc2Detune(float detune) { osc2Detune = detune; }
    float getOsc2Detune() const { return osc2Detune; }
    bool isOsc1Enabled() const { return osc1Enabled; }
    bool isOsc2Enabled() const { return osc2Enabled; }

    // Contrôles d'enveloppe
    void setAttackTime(float seconds) { attackTime = seconds; }
    float getAttackTime() const { return attackTime; }
    void setReleaseTime(float seconds) { releaseTime = seconds; }
    float getReleaseTime() const { return releaseTime; }

    // Contrôles du filtre
    void setFilterCutoff(float cutoff);
    float getFilterCutoff() const { return filterCutoff; }
    void setFilterResonance(float resonance);
    float getFilterResonance() const { return filterResonance; }

private:
    PaStream* stream;
    bool initialized;
    std::atomic<float> frequency;
    std::atomic<float> volume;
    std::atomic<float> phase1;
    std::atomic<float> phase2;
    std::atomic<bool> osc1Enabled;
    std::atomic<bool> osc2Enabled;
    std::atomic<float> osc2Detune;
    std::atomic<Waveform> osc1Waveform;
    std::atomic<float> osc1FrequencyOffset;

    // Paramètres du filtre
    std::atomic<float> filterCutoff;
    std::atomic<float> filterResonance;
    float filterCoeff;
    float filterFeedback;  // Pour la résonance
    float lastSample[2];   // Pour le filtre, un par canal
    float lastOutput[2];   // Pour la résonance

    // Paramètres d'enveloppe
    std::atomic<float> attackTime;
    std::atomic<float> releaseTime;
    std::chrono::steady_clock::time_point noteStartTime;
    std::optional<std::chrono::steady_clock::time_point> noteReleaseTime;

    // Audio callback function
    static int process(const void* inputBuffer, void* outputBuffer,
                      unsigned long framesPerBuffer,
                      const PaStreamCallbackTimeInfo* timeInfo,
                      PaStreamCallbackFlags statusFlags,
                      void* userData);

    // Sample rate and buffer settings
    static constexpr unsigned int SAMPLE_RATE = 44100;
    static constexpr unsigned int FRAMES_PER_BUFFER = 256;
    static constexpr unsigned int NUM_CHANNELS = 2;
};
