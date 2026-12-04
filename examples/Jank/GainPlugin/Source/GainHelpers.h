#pragma once

// Pointer helpers included by jank (via cpp/raw) and by the C++ side. Plain C++ only, no JUCE.

namespace jankgain
{
    inline void scale_sample (float* buffer, int index, float gain) { buffer[index] *= gain; }
    inline float read_sample (const float* buffer, int index)       { return buffer[index]; }
}
