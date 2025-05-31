#include "../header/Delay.h"
#include <algorithm>

Delay::Delay()
    : delayTime(0.5f)    // Valeur par défaut : 500ms
    , mix(0.5f)          // Valeur par défaut : 50%
    , readPos(0)
    , writePos(0)
    , bufferSize(0)
    , currentTimeInSeconds(0.0) {
}

Delay::~Delay() {
}

void Delay::setDelayTime(float seconds) {
    // Limiter entre 0.1 et 2.0 secondes
    seconds = std::max(0.1f, std::min(2.0f, seconds));
    delayTime.store(seconds);
}

void Delay::setMix(float value) {
    // Limiter entre 0 et 1
    value = std::max(0.0f, std::min(1.0f, value));
    mix.store(value);
}

void Delay::ensureBufferSize(size_t size) {
    if (size > delayBuffer.size()) {
        delayBuffer.resize(size, 0.0f);
        bufferSize = size;
    }
}

size_t Delay::calculateDelayLength(float sampleRate) const {
    return static_cast<size_t>(delayTime.load() * sampleRate);
}

void Delay::processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate) {
    // Mettre à jour le temps basé sur les samples
    currentTimeInSeconds += static_cast<double>(numFrames) / sampleRate;
    
    // Calculer la taille nécessaire du buffer
    size_t delaySamples = calculateDelayLength(sampleRate);
    size_t totalSize = delaySamples * numChannels;
    ensureBufferSize(totalSize);
    
    float currentMix = mix.load();
    
    for (size_t frame = 0; frame < numFrames; ++frame) {
        for (size_t channel = 0; channel < numChannels; ++channel) {
            size_t bufferIndex = frame * numChannels + channel;
            
            // Lire le sample retardé
            float delaySample = delayBuffer[readPos + channel];
            
            // Appliquer le mix et mettre à jour le buffer de sortie
            float currentSample = buffer[bufferIndex];
            buffer[bufferIndex] = currentSample + currentMix * delaySample;
            
            // Écrire dans le buffer de delay
            delayBuffer[writePos + channel] = currentSample;
        }
        
        // Avancer les positions dans le buffer circulaire
        readPos = (readPos + numChannels) % bufferSize;
        writePos = (writePos + numChannels) % bufferSize;
    }
}
