#include "../header/Envelope.h"
#include <cmath>

Envelope::Envelope()
    : attackTime(0.1f)
    , releaseTime(0.2f)
    , noteStartTime(std::chrono::steady_clock::now())
    , noteReleaseTime(std::nullopt) {
}

void Envelope::setAttackTime(float seconds) {
    if (seconds > 0.0f) {
        attackTime = seconds;
    }
}

void Envelope::setReleaseTime(float seconds) {
    if (seconds > 0.0f) {
        releaseTime = seconds;
    }
}

void Envelope::noteOn() {
    noteStartTime = std::chrono::steady_clock::now();
    noteReleaseTime = std::nullopt;
}

void Envelope::noteOff() {
    if (!noteReleaseTime) {  // Seulement si on n'est pas déjà en release
        noteReleaseTime = std::chrono::steady_clock::now();
    }
}

bool Envelope::isInRelease() const {
    if (!noteReleaseTime) return false;
    
    float releaseProgress = std::chrono::duration<float>(
        std::chrono::steady_clock::now() - *noteReleaseTime
    ).count();
    
    return releaseProgress < releaseTime;
}

float Envelope::calculateEnvelope() const {
    auto currentTime = std::chrono::steady_clock::now();
    float envelope = 1.0f;  // Valeur par défaut importante !

    if (noteReleaseTime) {
        float releaseProgress = std::chrono::duration<float>(currentTime - *noteReleaseTime).count();
        if (releaseProgress >= releaseTime) {
            envelope = 0.0f;
        } else {
            envelope = 1.0f - (releaseProgress / releaseTime);
        }
    } else {
        float attackProgress = std::chrono::duration<float>(currentTime - noteStartTime).count();
        if (attackProgress < attackTime) {
            envelope = attackProgress / attackTime;
        }
        // Sinon on garde envelope = 1.0f (sustain)
    }

    return envelope;
}

void Envelope::processBuffer(float* buffer, size_t numFrames) {
    float env = calculateEnvelope();
    for (size_t i = 0; i < numFrames; ++i) {
        buffer[i] *= env;
    }
}
