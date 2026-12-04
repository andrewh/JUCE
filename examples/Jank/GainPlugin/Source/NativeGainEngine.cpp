#include "GainEngine.h"

#include <algorithm>
#include <cmath>

namespace
{
    class NativeGainEngine final : public GainEngine
    {
    public:
        float dbToGain (float decibels) override
        {
            return decibels > -100.0f ? std::pow (10.0f, decibels * 0.05f) : 0.0f;
        }

        void applyGain (float* samples, int numSamples, float startGain, float endGain) override
        {
            const auto step = numSamples > 0 ? (endGain - startGain) / (float) numSamples : 0.0f;
            auto gain = startGain;

            for (int i = 0; i < numSamples; ++i)
            {
                samples[i] *= gain;
                gain += step;
            }
        }

        float peak (const float* samples, int numSamples) override
        {
            auto result = 0.0f;

            for (int i = 0; i < numSamples; ++i)
                result = std::max (result, std::abs (samples[i]));

            return result;
        }

        const char* getName() const override { return "native C++"; }
    };
}

std::unique_ptr<GainEngine> createNativeGainEngine()
{
    return std::make_unique<NativeGainEngine>();
}
