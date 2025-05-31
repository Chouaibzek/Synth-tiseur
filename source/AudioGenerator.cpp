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
    , osc2Detune(5.0f)
    , osc1Waveform(Waveform::SINE)
    , osc1FrequencyOffset(0.0f) {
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
    AudioGenerator* audio = static_cast<AudioGenerator*>(userData);
    float* out = static_cast<float*>(outputBuffer);

    const float freq = audio->frequency;
    const float vol = audio->volume;
    const float osc1Freq = freq + audio->osc1FrequencyOffset;  // Ajout du décalage pour OSC1
    const float phaseIncrement1 = osc1Freq / SAMPLE_RATE;
    const float phaseIncrement2 = freq / SAMPLE_RATE;  // OSC2 utilise la fréquence de base

    for (unsigned int i = 0; i < framesPerBuffer * NUM_CHANNELS; i += NUM_CHANNELS) {
        float sample = 0.0f;

        // Oscillateur 1
        if (audio->osc1Enabled) {
            float osc1Sample;
            switch (audio->osc1Waveform) {
                case Waveform::SINE:
                    osc1Sample = generateSineWave(audio->phase1);
                    break;
                case Waveform::SQUARE:
                    osc1Sample = generateSquareWave(audio->phase1);
                    break;
                case Waveform::SAW:
                    osc1Sample = generateSawWave(audio->phase1);
                    break;
                default:
                    osc1Sample = 0.0f;
            }
            sample += osc1Sample;
        }

        // Oscillateur 2 (toujours en dent de scie)
        if (audio->osc2Enabled) {
            sample += generateSawWave(audio->phase2);
        }

        // Mise à jour des phases
        audio->phase1 += phaseIncrement1;
        if (audio->phase1 >= 1.0f) audio->phase1 -= 1.0f;

        audio->phase2 += phaseIncrement2;
        if (audio->phase2 >= 1.0f) audio->phase2 -= 1.0f;

        // Application du volume et copie dans les deux canaux
        sample *= vol * 0.5f;  // Division par 2 pour éviter la saturation
        out[i] = out[i + 1] = sample;
    }

    return paContinue;
}
