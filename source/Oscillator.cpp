#include "../header/Oscillator.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Oscillator::Oscillator()
    : frequency(440.0f)
    , detune(0.0f)
    , waveform(Waveform::SINE)
    , enabled(false)
    , phase(0.0f) {
}

void Oscillator::setFrequency(float freq) {
    if (freq >= 20.0f && freq <= 20000.0f) {
        frequency = freq;
    }
}

void Oscillator::setDetune(float det) {
    detune = det;
}

void Oscillator::setWaveform(Waveform wf) {
    waveform = wf;
}

void Oscillator::setEnabled(bool en) {
    enabled = en;
}

float Oscillator::generateSine(float phase) {
    return 0.5f * std::cos(phase);  // Amplitude normalisée à [-0.5, 0.5]
}

float Oscillator::generateSquare(float phase) {
    return phase < M_PI ? 0.5f : -0.5f;  // Amplitude normalisée à [-0.5, 0.5]
}

float Oscillator::generateSaw(float phase) {
    return ((phase / (2.0f * M_PI)) * 2.0f - 1.0f) * 0.5f;  // Amplitude normalisée à [-0.5, 0.5]
}

void Oscillator::processBuffer(float* buffer, size_t numFrames, float sampleRate) {
    // On ne vérifie plus enabled ici car la release doit continuer même si désactivé
    float actualFreq = frequency * (1.0f + detune / 100.0f);
    float phaseStep = 2.0f * M_PI * actualFreq / sampleRate;
    float currentPhase = phase.load();  // Thread-safe phase loading

    for (size_t i = 0; i < numFrames; ++i) {
        float sample = 0.0f;
        
        switch (waveform.load()) {  // Thread-safe waveform loading
            case Waveform::SQUARE:
                sample = generateSquare(currentPhase);
                break;
            case Waveform::SAW:
                sample = generateSaw(currentPhase);
                break;
            default: // SINE
                sample = generateSine(currentPhase);
        }
        
        buffer[i] += sample;
        
        currentPhase += phaseStep;
        // Utilisation de fmod pour une meilleure précision numérique
        currentPhase = std::fmod(currentPhase, 2.0f * M_PI);
        if (currentPhase < 0) {
            currentPhase += 2.0f * M_PI;  // Garantit une phase positive
        }
    }
    
    phase.store(currentPhase);  // Thread-safe phase storing
}
