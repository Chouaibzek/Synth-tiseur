#pragma once
#include <chrono>
#include <optional>

class Envelope {
public:
    Envelope();
    
    void setAttackTime(float seconds);
    void setReleaseTime(float seconds);
    float getAttackTime() const { return attackTime; }
    float getReleaseTime() const { return releaseTime; }
    
    void noteOn();
    void noteOff();
    void processBuffer(float* buffer, size_t numFrames);
    
    // Vérifie si l'enveloppe est en phase de release et n'est pas terminée
    bool isInRelease() const;

private:
    float attackTime;
    float releaseTime;
    std::chrono::steady_clock::time_point noteStartTime;
    std::optional<std::chrono::steady_clock::time_point> noteReleaseTime;
    
    float calculateEnvelope() const;
};
