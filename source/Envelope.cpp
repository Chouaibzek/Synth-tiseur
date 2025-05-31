#include "../header/Envelope.h"
#include <algorithm>

Envelope::Envelope()
    : attackTime(0.1f)
    , releaseTime(0.2f)
    , currentTimeInSeconds(0.0)
    , noteStartTime(0.0)
    , noteReleaseTime(std::nullopt) {
}

void Envelope::setAttackTime(float seconds) {
    if (seconds > 0.0f) {
        attackTime.store(seconds);
    }
}

void Envelope::setReleaseTime(float seconds) {
    if (seconds > 0.0f) {
        releaseTime.store(seconds);
    }
}

void Envelope::noteOn() {
    noteStartTime = currentTimeInSeconds;
    noteReleaseTime = std::nullopt;
}

void Envelope::noteOff() {
    if (!noteReleaseTime) {
        noteReleaseTime = currentTimeInSeconds;
    }
}

bool Envelope::isInRelease() const {
    if (!noteReleaseTime) return false;
    
    float releaseProgress = static_cast<float>(currentTimeInSeconds - *noteReleaseTime);
    return releaseProgress < releaseTime.load();
}

float Envelope::calculateEnvelope(double time) const {
    if (!noteReleaseTime) {
        // Phase d'attack ou sustain
        float attackProgress = static_cast<float>(time - noteStartTime);
        float attack = attackTime.load();
        
        if (attackProgress < attack) {
            return attackProgress / attack;  // Croissance linéaire pendant l'attack
        }
        return 1.0f;  // Sustain
    } else {
        // Phase de release
        float releaseProgress = static_cast<float>(time - *noteReleaseTime);
        float release = releaseTime.load();
        
        if (releaseProgress >= release) {
            return 0.0f;  // Fin du son
        }
        return 1.0f - (releaseProgress / release);  // Décroissance linéaire pendant le release
    }
}

void Envelope::processBuffer(float* buffer, size_t numFrames, float sampleRate) {
    double timeIncrement = 1.0 / sampleRate;
    
    for (size_t i = 0; i < numFrames; ++i) {
        float envelope = calculateEnvelope(currentTimeInSeconds);
        buffer[i] *= envelope;
        currentTimeInSeconds += timeIncrement;
    }
}
