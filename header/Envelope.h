#pragma once
#include <chrono>
#include <optional>
#include <atomic>
#include <mutex>

class Envelope {
public:
    Envelope();
    
    void setAttackTime(float seconds);
    void setReleaseTime(float seconds);
    float getAttackTime() const { return attackTime.load(); }
    float getReleaseTime() const { return releaseTime.load(); }
    
    void noteOn();
    void noteOff();
    void processBuffer(float* buffer, size_t numFrames);
    
    bool isInRelease() const;

private:
    std::atomic<float> attackTime;
    std::atomic<float> releaseTime;
    
    mutable std::mutex timeMutex;  // Protège les timepoints
    std::chrono::steady_clock::time_point noteStartTime;
    std::optional<std::chrono::steady_clock::time_point> noteReleaseTime;
    
    float calculateEnvelope() const;
};
