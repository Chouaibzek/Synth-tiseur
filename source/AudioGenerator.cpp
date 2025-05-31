#include "../header/AudioGenerator.h"
#include <cmath>
#include <atomic>
#include <chrono>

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
    , osc2Detune(5.0f)
    , osc1Waveform(Waveform::SINE)
    , osc1FrequencyOffset(0.0f)
    , attackTime(0.1f)
    , releaseTime(0.2f)
    , filterCutoff(20000.0f)
    , filterResonance(0.0f)
    , filterCoeff(1.0f)
    , filterFeedback(0.0f)
    , noteStartTime(std::chrono::steady_clock::now())
    , noteReleaseTime(std::nullopt) {
    lastSample[0] = lastSample[1] = 0.0f;
    lastOutput[0] = lastOutput[1] = 0.0f;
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

void AudioGenerator::setFilterCutoff(float cutoff) {
    if (cutoff >= 20.0f && cutoff <= 20000.0f) {
        filterCutoff = cutoff;
        // Calcul du coefficient alpha pour le filtre passe-bas
        float dt = 1.0f / SAMPLE_RATE;
        float tau = 1.0f / (2.0f * M_PI * cutoff);
        filterCoeff = dt / (tau + dt);  // alpha entre 0 et 1
        
        // Mise à jour du feedback de résonance
        float resonance = filterResonance;
        filterFeedback = resonance * (1.0f - filterCoeff);
    }
}

void AudioGenerator::setFilterResonance(float resonance) {
    if (resonance >= 0.0f && resonance <= 1.0f) {
        filterResonance = resonance;
        // Mise à jour du feedback de résonance
        filterFeedback = resonance * (1.0f - filterCoeff);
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

// Fonctions helper pour la génération des formes d'onde
static float generateSineWave(float phase) {
    return std::sin(2.0f * M_PI * phase);
}

static float generateSquareWave(float phase) {
    return phase < 0.5f ? 1.0f : -1.0f;
}

static float generateSawWave(float phase) {
    return 2.0f * phase - 1.0f;
}

int AudioGenerator::process(const void* inputBuffer, void* outputBuffer,
                          unsigned long framesPerBuffer,
                          const PaStreamCallbackTimeInfo* timeInfo,
                          PaStreamCallbackFlags statusFlags,
                          void* userData) {
    auto* out = static_cast<float*>(outputBuffer);
    auto* generator = static_cast<AudioGenerator*>(userData);

    // Get current time for envelope calculations
    auto currentTime = std::chrono::steady_clock::now();
    float envelope = 1.0f;

    // Calculate envelope
    if (generator->noteReleaseTime) {
        float releaseProgress = std::chrono::duration<float>(currentTime - *generator->noteReleaseTime).count();
        if (releaseProgress >= generator->releaseTime) {
            envelope = 0.0f;
        } else {
            envelope = 1.0f - (releaseProgress / generator->releaseTime);
        }
    } else {
        float attackProgress = std::chrono::duration<float>(currentTime - generator->noteStartTime).count();
        if (attackProgress < generator->attackTime) {
            envelope = attackProgress / generator->attackTime;
        }
    }

    // Process each frame
    for (unsigned long i = 0; i < framesPerBuffer; i++) {
        float sample = 0.0f;

        // Oscillator 1
        if (generator->osc1Enabled || generator->noteReleaseTime) {  // Continuer pendant la release
            float freq1 = generator->frequency * (1.0f + generator->osc1FrequencyOffset);
            float phaseIncrement1 = (2.0f * M_PI * freq1) / SAMPLE_RATE;
            
            switch (generator->osc1Waveform) {
                case Waveform::SQUARE:
                    sample += generateSquareWave(generator->phase1);
                    break;
                case Waveform::SAW:
                    sample += generateSawWave(generator->phase1);
                    break;
                default: // SINE
                    sample += std::sin(generator->phase1);
            }
            
            generator->phase1 += phaseIncrement1;
            if (generator->phase1 >= 2.0f * M_PI) {
                generator->phase1 -= 2.0f * M_PI;
            }
        }

        // Oscillator 2
        if (generator->osc2Enabled || generator->noteReleaseTime) {  // Continuer pendant la release
            float freq2 = generator->frequency * (1.0f + generator->osc2Detune / 100.0f);
            float phaseIncrement2 = (2.0f * M_PI * freq2) / SAMPLE_RATE;
            sample += std::sin(generator->phase2);
            generator->phase2 += phaseIncrement2;
            if (generator->phase2 >= 2.0f * M_PI) {
                generator->phase2 -= 2.0f * M_PI;
            }
        }

        // Normalize if both oscillators are active or in release
        if ((generator->osc1Enabled || generator->noteReleaseTime) && 
            (generator->osc2Enabled || generator->noteReleaseTime)) {
            sample *= 0.5f;
        }

        // Apply envelope and volume
        sample *= envelope * generator->volume;

        // Apply low-pass filter with resonance
        for (int channel = 0; channel < NUM_CHANNELS; channel++) {
            // Ajouter la résonance au signal d'entrée
            float input = sample + generator->filterFeedback * (generator->lastOutput[channel] - generator->lastSample[channel]);
            
            // Appliquer le filtre passe-bas
            generator->lastSample[channel] += generator->filterCoeff * (input - generator->lastSample[channel]);
            
            // Sauvegarder la sortie pour la résonance
            generator->lastOutput[channel] = generator->lastSample[channel];
            
            *out++ = generator->lastSample[channel];
        }
    }

    return paContinue;
}
