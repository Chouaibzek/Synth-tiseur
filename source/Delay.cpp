#include "../header/Delay.h"
#include <algorithm>
#include <cmath>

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
    if (delayBuffer.size() < size) {
        delayBuffer.resize(size, 0.0f);
        bufferSize = size;
        readPos = 0;
        writePos = 0;
    }
}

size_t Delay::calculateDelayLength(float sampleRate) const {
    return static_cast<size_t>(delayTime.load() * sampleRate);
}

void Delay::processBuffer(float* buffer, size_t numFrames, size_t numChannels, float sampleRate) {
    // Mettre à jour le temps courant basé sur les samples
    currentTimeInSeconds += numFrames / sampleRate;
    
    // Calculer la taille du delay en samples
    size_t delaySamples = calculateDelayLength(sampleRate);
    size_t totalSize = delaySamples * numChannels;
    
    // S'assurer que le buffer est assez grand
    ensureBufferSize(totalSize);
    
    float delayMix = mix.load();
    
    // Traiter chaque frame
    for (size_t i = 0; i < numFrames; ++i) {
        for (size_t channel = 0; channel < numChannels; ++channel) {
            size_t bufferIndex = i * numChannels + channel;
            
            // Calculer la position de lecture en tenant compte du delay
            size_t actualReadPos = (writePos - delaySamples * numChannels + bufferSize) % bufferSize;
            
            // Lire l'échantillon retardé
            float delayedSample = delayBuffer[actualReadPos];
            
            // Mixer le signal original avec le signal retardé
            float originalSample = buffer[bufferIndex];
            buffer[bufferIndex] = originalSample + delayMix * delayedSample;
            
            // Écrire le nouveau sample dans le buffer de delay
            delayBuffer[writePos] = originalSample;  // Stocker le signal original, pas le mixé
            
            // Avancer les positions
            writePos = (writePos + 1) % bufferSize;
        }
    }
}
