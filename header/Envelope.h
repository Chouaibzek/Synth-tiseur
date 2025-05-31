#pragma once
#include <atomic>
#include <optional>

class Envelope {
public:
    Envelope();
    
    void setAttackTime(float seconds);
    void setReleaseTime(float seconds);
    float getAttackTime() const { return attackTime.load(); }
    float getReleaseTime() const { return releaseTime.load(); }
    
    void noteOn();
    void noteOff();
    void processBuffer(float* buffer, size_t numFrames, float sampleRate);
    
    bool isInRelease() const;

private:
    std::atomic<float> attackTime;
    std::atomic<float> releaseTime;
    
    double currentTimeInSeconds;  // Temps basé sur les samples
    double noteStartTime;        // Temps de début de note
    std::optional<double> noteReleaseTime;  // Temps de relâchement de note
    
    float calculateEnvelope(double time) const;
};
