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
    return std::sin(phase);
}

float Oscillator::generateSquare(float phase) {
    return phase < M_PI ? 1.0f : -1.0f;
}

float Oscillator::generateSaw(float phase) {
    return (phase / (2.0f * M_PI)) * 2.0f - 1.0f;
}

void Oscillator::processBuffer(float* buffer, size_t numFrames, float sampleRate) {
    // On ne vérifie plus enabled ici car la release doit continuer même si désactivé
    float actualFreq = frequency * (1.0f + detune / 100.0f);
    float phaseIncrement = 2.0f * M_PI * actualFreq / sampleRate;

    for (size_t i = 0; i < numFrames; ++i) {
        float sample = 0.0f;
        
        switch (waveform) {
            case Waveform::SQUARE:
                sample = generateSquare(phase);
                break;
            case Waveform::SAW:
                sample = generateSaw(phase);
                break;
            default: // SINE
                sample = generateSine(phase);
        }
        
        buffer[i] += sample;
        
        phase += phaseIncrement;
        while (phase >= 2.0f * M_PI) {
            phase -= 2.0f * M_PI;
        }
    }
}
