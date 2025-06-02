#include "../header/AudioGenerator.h"
#include <cmath>
#include <iostream>

// Define M_PI if not available
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

AudioGenerator::AudioGenerator() 
    : stream(nullptr)
    , initialized(false)
    , frequency(440.0f)
    , volume(0.3f)
    , oscillator1(std::make_unique<Oscillator>())
    , oscillator2(std::make_unique<Oscillator>())
    , envelope(std::make_unique<Envelope>())
    , filter(std::make_unique<Filter>())
    , delay(std::make_unique<Delay>())
    , mixBuffer(new float[FRAMES_PER_BUFFER * NUM_CHANNELS]()) {  // Buffer stéréo initialisé à 0
    
    // Configuration initiale des oscillateurs
    oscillator1->setEnabled(true);
    oscillator1->setWaveform(Waveform::SINE);
    oscillator1->setFrequency(frequency);
    
    // OSC2 désactivé par défaut, fixé en dent de scie
    oscillator2->setEnabled(false);
    oscillator2->setWaveform(Waveform::SAW);
    oscillator2->setFrequency(frequency);  // Suit la fréquence initiale
    oscillator2->setFrequencyOffset(0.0f); // Pas d'offset pour OSC2
    
    // Configuration initiale du filtre
    filter->setCutoff(20000.0f);  // Ouvrir complètement le filtre par défaut
    filter->setResonance(0.0f);   // Pas de résonance par défaut
}

AudioGenerator::~AudioGenerator() {
    if (initialized) {
        close();
    }
    delete[] mixBuffer;
}

void AudioGenerator::setFrequency(float freq) {
    if (freq >= 20.0f && freq <= 20000.0f) {
        frequency = freq;
        oscillator1->setFrequency(freq);
        oscillator2->setFrequency(freq);  // OSC2 suit aussi la fréquence
    }
}

void AudioGenerator::setVolume(float vol) {
    if (vol >= 0.0f && vol <= 1.0f) {
        volume = vol;
    }
}

bool AudioGenerator::init() {
    if (initialized) {
        std::cerr << "AudioGenerator already initialized" << std::endl;
        return true;
    }

    PaError err = Pa_Initialize();
    if (err != paNoError) {
        std::cerr << "PortAudio error: " << Pa_GetErrorText(err) << std::endl;
        return false;
    }

    err = Pa_OpenDefaultStream(&stream,
                             0,                    // No input channels
                             NUM_CHANNELS,         // Stereo output
                             paFloat32,            // 32-bit floating point output
                             SAMPLE_RATE,
                             FRAMES_PER_BUFFER,    // Frames per buffer
                             &AudioGenerator::process,
                             this);

    if (err != paNoError) {
        std::cerr << "PortAudio error: " << Pa_GetErrorText(err) << std::endl;
        Pa_Terminate();
        return false;
    }

    err = Pa_StartStream(stream);
    if (err != paNoError) {
        std::cerr << "PortAudio error: " << Pa_GetErrorText(err) << std::endl;
        Pa_CloseStream(stream);
        Pa_Terminate();
        return false;
    }

    initialized = true;
    std::cout << "Audio generator initialized successfully" << std::endl;
    return true;
}

void AudioGenerator::close() {
    if (!initialized) return;

    if (stream) {
        Pa_StopStream(stream);
        Pa_CloseStream(stream);
        stream = nullptr;
    }

    Pa_Terminate();
    initialized = false;
    std::cout << "Audio generator closed" << std::endl;
}

int AudioGenerator::process(const void* inputBuffer, void* outputBuffer,
                          unsigned long framesPerBuffer,
                          const PaStreamCallbackTimeInfo* timeInfo,
                          PaStreamCallbackFlags statusFlags,
                          void* userData) {
    auto* out = static_cast<float*>(outputBuffer);
    auto* generator = static_cast<AudioGenerator*>(userData);
    
    if (!generator || !out) return paAbort;
    
    // Réinitialiser le buffer de mixage
    std::fill(generator->mixBuffer, generator->mixBuffer + (framesPerBuffer * NUM_CHANNELS), 0.0f);
    
    // Buffer temporaire mono pour les oscillateurs
    float monoBuffer[FRAMES_PER_BUFFER] = {0};
    float osc2Buffer[FRAMES_PER_BUFFER] = {0};
    
    // Vérifier si on est en release pour OSC1 uniquement
    bool inRelease = generator->envelope->isInRelease();
    
    // Process oscillator 1 avec enveloppe
    if (generator->oscillator1->isEnabled() || inRelease) {
        generator->oscillator1->processBuffer(monoBuffer, framesPerBuffer, SAMPLE_RATE);
        // Appliquer l'enveloppe uniquement à OSC1
        generator->envelope->processBuffer(monoBuffer, framesPerBuffer, SAMPLE_RATE);
    }
    
    // Process oscillator 2 sans enveloppe
    if (generator->oscillator2->isEnabled()) {
        generator->oscillator2->processBuffer(osc2Buffer, framesPerBuffer, SAMPLE_RATE);
    }
    
    // Mixer les deux oscillateurs
    for (size_t i = 0; i < framesPerBuffer; ++i) {
        float mixedSample = monoBuffer[i];
        if (generator->oscillator2->isEnabled()) {
            if (generator->oscillator1->isEnabled() || generator->envelope->isInRelease()) {
                // Si les deux oscillateurs sont actifs, on fait la moyenne
                mixedSample = (mixedSample + osc2Buffer[i]) * 0.5f;
            } else {
                // Si seul OSC2 est actif, on prend son signal tel quel
                mixedSample = osc2Buffer[i];
            }
        }
        generator->mixBuffer[i * NUM_CHANNELS] = mixedSample;
        generator->mixBuffer[i * NUM_CHANNELS + 1] = mixedSample;
    }
    
    // Apply volume
    float vol = generator->volume.load();
    for (size_t i = 0; i < framesPerBuffer * NUM_CHANNELS; ++i) {
        generator->mixBuffer[i] *= vol;
    }
    
    // Apply delay
    generator->delay->processBuffer(generator->mixBuffer, framesPerBuffer, NUM_CHANNELS, SAMPLE_RATE);
    
    // Apply filter
    generator->filter->processBuffer(generator->mixBuffer, framesPerBuffer, NUM_CHANNELS, SAMPLE_RATE);
    
    // Copy to output buffer
    std::copy(generator->mixBuffer, generator->mixBuffer + (framesPerBuffer * NUM_CHANNELS), out);
    
    return paContinue;
}

void AudioGenerator::noteOn(int noteNumber) {
    // Calcul de la fréquence selon la formule spécifiée : 220 * 2^(numeroNote/12.0)
    // où numeroNote varie de 0 à 11
    if (noteNumber >= 0 && noteNumber < 12) {
        float freq = 220.0f * std::pow(2.0f, noteNumber / 12.0f);
        setFrequency(freq);
        
        if (oscillator1->isEnabled()) {
            oscillator1->setNoteOn(true);
            envelope->noteOn();
        }
        
        if (oscillator2->isEnabled()) {
            oscillator2->setNoteOn(true);
        }
    }
}

void AudioGenerator::noteOff() {
    oscillator1->setNoteOn(false);
    oscillator2->setNoteOn(false);  // Arrête le son mais garde l'état enabled
    envelope->noteOff();
}

void AudioGenerator::setOsc2Enabled(bool enabled) {
    oscillator2->setEnabled(enabled);  // On stocke l'état de la checkbox
    oscillator2->setNoteOn(false);    // On s'assure que le son est coupé initialement
}

void AudioGenerator::setOsc1Enabled(bool enabled) {
    oscillator1->setEnabled(enabled);  // On stocke l'état de la checkbox
    if (!enabled) {
        oscillator1->setNoteOn(false);  // On coupe le son si désactivé
        envelope->noteOff();            // On déclenche le release
    }
}
