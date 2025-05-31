#include "../header/AudioGenerator.h"
#include <cmath>
#include <atomic>

// Define M_PI if not available
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

AudioGenerator::AudioGenerator() 
    : stream(nullptr)
    , initialized(false)
    , frequency(440.0f)
    , volume(0.3f)
    , phase1(0.0f)
    , phase2(0.0f)
    , osc1Enabled(true)
    , osc2Enabled(false)
    , osc2Detune(5.0f) {
}

AudioGenerator::~AudioGenerator() {
    close();
}

void AudioGenerator::setFrequency(float freq) {
    if (freq >= 20.0f && freq <= 20000.0f) {
        frequency = freq;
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

    // Initialize PortAudio
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        std::cerr << "PortAudio error: " << Pa_GetErrorText(err) << std::endl;
        return false;
    }

    // Open an audio stream
    err = Pa_OpenDefaultStream(&stream,
                             0,                    // No input channels
                             NUM_CHANNELS,         // Stereo output
                             paFloat32,            // 32-bit floating point output
                             SAMPLE_RATE,
                             FRAMES_PER_BUFFER,
                             &AudioGenerator::process,
                             this);               // Pass this instance to callback

    if (err != paNoError) {
        std::cerr << "PortAudio error: " << Pa_GetErrorText(err) << std::endl;
        Pa_Terminate();
        return false;
    }

    // Start the stream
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
    AudioGenerator* audio = static_cast<AudioGenerator*>(userData);
    float* out = static_cast<float*>(outputBuffer);
    
    // Récupérer les paramètres actuels
    float currentFreq = audio->frequency;
    float currentVol = audio->volume;
    float currentPhase1 = audio->phase1;
    float currentPhase2 = audio->phase2;
    bool osc1Active = audio->osc1Enabled;
    bool osc2Active = audio->osc2Enabled;
    float detune = audio->osc2Detune;
    
    // Si les deux oscillateurs sont désactivés, sortir du silence
    if (!osc1Active && !osc2Active) {
        for (unsigned int i = 0; i < framesPerBuffer * 2; i++) {
            out[i] = 0.0f;
        }
        return paContinue;
    }
    
    // Calculer les incréments de phase
    const float phaseIncrement1 = 2.0f * M_PI * currentFreq / SAMPLE_RATE;
    const float phaseIncrement2 = 2.0f * M_PI * (currentFreq + detune) / SAMPLE_RATE;
    
    // Générer le son
    for (unsigned int i = 0; i < framesPerBuffer; i++) {
        float sample = 0.0f;
        
        // Mixer les oscillateurs actifs
        if (osc1Active) {
            sample += std::sin(currentPhase1);
            currentPhase1 += phaseIncrement1;
            if (currentPhase1 >= 2.0f * M_PI) {
                currentPhase1 -= 2.0f * M_PI;
            }
        }
        
        if (osc2Active) {
            sample += std::sin(currentPhase2);
            currentPhase2 += phaseIncrement2;
            if (currentPhase2 >= 2.0f * M_PI) {
                currentPhase2 -= 2.0f * M_PI;
            }
        }
        
        // Normaliser et appliquer le volume
        sample *= currentVol * 0.5f;  // Division par 2 pour éviter la saturation
        
        // Sortie stéréo
        out[i*2] = sample;
        out[i*2+1] = sample;
    }
    
    // Sauvegarder les phases
    audio->phase1 = currentPhase1;
    audio->phase2 = currentPhase2;
    
    return paContinue;
}
