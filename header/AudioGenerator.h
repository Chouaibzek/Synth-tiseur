#pragma once

#include "portaudio.h"
#include "Oscillator.h"
#include "Envelope.h"
#include "Filter.h"
#include "Delay.h"
#include <memory>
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
    void setOsc1Waveform(Waveform waveform) { oscillator1->setWaveform(waveform); }
    Waveform getOsc1Waveform() const { return oscillator1->getWaveform(); }
    void setOsc1Enabled(bool enabled) { 
        bool wasActive = isAnyOscillatorEnabled();
        oscillator1->setEnabled(enabled);
        updateEnvelopeState(wasActive);
    }
    void setOsc1FrequencyOffset(float offset) { oscillator1->setDetune(offset); }
    float getOsc1FrequencyOffset() const { return oscillator1->getDetune(); }
    
    void setOsc2Enabled(bool enabled) { 
        bool wasActive = isAnyOscillatorEnabled();
        oscillator2->setEnabled(enabled);
        updateEnvelopeState(wasActive);
    }
    void setOsc2Detune(float detune) { oscillator2->setDetune(detune); }
    float getOsc2Detune() const { return oscillator2->getDetune(); }
    bool isOsc1Enabled() const { return oscillator1->isEnabled(); }
    bool isOsc2Enabled() const { return oscillator2->isEnabled(); }

    // Contrôles d'enveloppe
    void setAttackTime(float seconds) { envelope->setAttackTime(seconds); }
    float getAttackTime() const { return envelope->getAttackTime(); }
    void setReleaseTime(float seconds) { envelope->setReleaseTime(seconds); }
    float getReleaseTime() const { return envelope->getReleaseTime(); }

    // Contrôles du filtre
    void setFilterCutoff(float cutoff) { filter->setCutoff(cutoff); }
    float getFilterCutoff() const { return filter->getCutoff(); }
    void setFilterResonance(float resonance) { filter->setResonance(resonance); }
    float getFilterResonance() const { return filter->getResonance(); }

    // Contrôles du delay
    void setDelayTime(float seconds) { delay->setDelayTime(seconds); }
    float getDelayTime() const { return delay->getDelayTime(); }
    void setDelayMix(float mix) { delay->setMix(mix); }
    float getDelayMix() const { return delay->getMix(); }

    // Contrôle des notes
    void noteOn(int noteNumber);
    void noteOff();

    // Conversion note MIDI vers fréquence
    static float noteToFrequency(int noteNumber) {
        return 440.0f * std::pow(2.0f, (noteNumber - 69) / 12.0f);
    }

private:
    bool isAnyOscillatorEnabled() const {
        return oscillator1->isEnabled() || oscillator2->isEnabled();
    }

    void updateEnvelopeState(bool wasActive) {
        bool isActive = isAnyOscillatorEnabled();
        if (isActive && !wasActive) {
            envelope->noteOn();
        } else if (!isActive && wasActive) {
            envelope->noteOff();
        }
    }

    PaStream* stream;
    bool initialized;
    std::atomic<float> frequency;
    std::atomic<float> volume;

    // Modules audio
    std::unique_ptr<Oscillator> oscillator1;
    std::unique_ptr<Oscillator> oscillator2;
    std::unique_ptr<Envelope> envelope;
    std::unique_ptr<Filter> filter;
    std::unique_ptr<Delay> delay;
    
    // Buffer audio
    float* mixBuffer;  // Buffer stéréo pour le mixage final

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
