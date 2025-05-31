#include "../header/Delay.h"
#include <algorithm>
#include <cmath>

Delay::Delay()
    : delayTime(0.5f)    // Valeur par défaut : 500ms
    , mix(0.5f)          // Valeur par défaut : 50%
    , writePos(0)
    , maxDelaySamples(0)
    , lastDelayTime(0.5f) {
    // Initialiser le filtre passe-bas pour le delay
    previousDelayedSample[0] = 0.0f;
    previousDelayedSample[1] = 0.0f;
}

Delay::~Delay() {
}

void Delay::setDelayTime(float seconds) {
    // Limiter entre 0.1 et 2.0 secondes
    seconds = std::max(0.1f, std::min(2.0f, seconds));
    lastDelayTime = delayTime.load();
    delayTime.store(seconds);
}

void Delay::setMix(float value) {
    // Limiter entre 0 et 1
    value = std::max(0.0f, std::min(1.0f, value));
    mix.store(value);
}

void Delay::ensureBufferSize(size_t size) {
    if (delayBuffer.size() < size) {
        delayBuffer.resize(size, 0.0f);
        writePos = 0;
    }
}

float Delay::interpolateDelaySample(float* buffer, size_t readPos, size_t totalSamples, size_t channel) {
    // Interpolation linéaire entre les échantillons
    size_t nextPos = (readPos + 1) % totalSamples;
    float frac = 0.5f; // Point médian pour un son plus doux
    return buffer[readPos] * (1.0f - frac) + buffer[nextPos] * frac;
}

float Delay::applyLowPassFilter(float input, size_t channel) {
    // Filtre passe-bas simple pour adoucir le son
    constexpr float alpha = 0.3f;
    float output = alpha * input + (1.0f - alpha) * previousDelayedSample[channel];
    previousDelayedSample[channel] = output;
    return output;
}

void Delay::processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate) {
    // Calculer la taille du delay en samples
    size_t delaySamples = static_cast<size_t>(delayTime.load() * sampleRate);
    size_t totalSamples = delaySamples * numChannels;
    
    // S'assurer que le buffer est assez grand et qu'il y a au moins un sample de delay
    if (delaySamples == 0) return;
    ensureBufferSize(totalSamples);
    
    float delayMix = mix.load();
    
    // Traiter chaque frame
    for (size_t i = 0; i < numFrames; ++i) {
        // Calculer la position de lecture une fois par frame
        size_t frameReadPos = (writePos + totalSamples - delaySamples * numChannels) % totalSamples;
        
        for (size_t channel = 0; channel < numChannels; ++channel) {
            size_t bufferIndex = i * numChannels + channel;
            
            // Calculer les indices de lecture/écriture corrects pour le canal
            size_t readIndex = (frameReadPos + channel) % totalSamples;
            size_t writeIndex = (writePos + channel) % totalSamples;
            
            // Lire et interpoler l'échantillon retardé
            float delayedSample = interpolateDelaySample(delayBuffer.data(), readIndex, totalSamples, channel);
            
            // Appliquer le filtre passe-bas pour adoucir le son
            delayedSample = applyLowPassFilter(delayedSample, channel);
            
            float originalSample = buffer[bufferIndex];
            
            // Mixage crossfade entre original et delay
            buffer[bufferIndex] = originalSample * (1.0f - delayMix) + delayedSample * delayMix;
            
            // Stocker uniquement le signal original dans le buffer de delay
            delayBuffer[writeIndex] = originalSample;
        }
        
        // Avancer la position d'écriture
        writePos = (writePos + numChannels) % totalSamples;
    }
}
