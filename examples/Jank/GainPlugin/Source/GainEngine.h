#pragma once

#include <memory>

// The DSP seam of the plug-in. Everything the processor needs from the gain algorithm goes through
// this interface, so the same plug-in can run the gain law and block processing in jank or in plain
// C++ (the default when jank is not available).
class GainEngine
{
public:
    virtual ~GainEngine() = default;

    // Maps the user-facing decibel value to a linear gain. Called off the audio thread.
    virtual float dbToGain (float decibels) = 0;

    // Multiplies n samples by a gain that ramps linearly from startGain to endGain. Audio thread.
    virtual void applyGain (float* samples, int numSamples, float startGain, float endGain) = 0;

    // Returns the peak absolute sample value in the block. Audio thread.
    virtual float peak (const float* samples, int numSamples) = 0;

    virtual const char* getName() const = 0;
};

// Plain C++ implementation, always available.
std::unique_ptr<GainEngine> createNativeGainEngine();

// jank implementation. Returns nullptr when the plug-in was built without jank, or if jank failed to
// load the module (the reason is written to errorMessage).
std::unique_ptr<GainEngine> createJankGainEngine (const char* moduleFile, const char* includeDir, const char** errorMessage);
