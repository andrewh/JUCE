#include <cmath>
#include <cstdio>
#include <vector>

#include "../Source/GainEngine.h"

static int failures = 0;

static void check (bool ok, const char* what)
{
    if (! ok) { std::printf ("FAIL: %s\n", what); ++failures; }
}

int main()
{
    auto engine = createNativeGainEngine();

    check (std::abs (engine->dbToGain (0.0f) - 1.0f) < 1e-6f, "0 dB is unity");
    check (std::abs (engine->dbToGain (-6.0206f) - 0.5f) < 1e-3f, "-6 dB is about 0.5");
    check (engine->dbToGain (-120.0f) == 0.0f, "below -100 dB is silence");

    std::vector<float> block (100, 1.0f);
    engine->applyGain (block.data(), 100, 0.0f, 1.0f);
    check (block.front() == 0.0f, "ramp starts at start gain");
    check (std::abs (block[50] - 0.5f) < 1e-5f, "ramp is linear");
    check (block.back() < 1.0f, "ramp ends just under end gain");

    std::vector<float> flat (64, -0.75f);
    engine->applyGain (flat.data(), 64, 2.0f, 2.0f);
    check (std::abs (engine->peak (flat.data(), 64) - 1.5f) < 1e-6f, "peak of constant gain");

    std::printf (failures == 0 ? "all passed\n" : "%d failed\n", failures);
    return failures;
}
