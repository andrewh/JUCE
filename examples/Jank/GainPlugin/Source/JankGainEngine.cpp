#include "GainEngine.h"

#ifdef JANK_GAIN_HAS_JANK

#include <jank/c_api.h>

namespace
{
    // Embeds jank through its C API. Calling convention inferred from c_api.h: load the module,
    // intern each var, deref it to get the function object, and jank_callN it.
    class JankGainEngine final : public GainEngine
    {
    public:
        JankGainEngine (jank_object_ref dbToGainFn, jank_object_ref applyFn, jank_object_ref peakFn)
            : dbToGainVar (dbToGainFn), applyGainVar (applyFn), peakVar (peakFn) {}

        float dbToGain (float decibels) override
        {
            return (float) jank_to_real (jank_call1 (dbToGainVar, jank_real_create (decibels)));
        }

        void applyGain (float* samples, int numSamples, float startGain, float endGain) override
        {
            // Note: this allocates through jank's GC and is not real-time safe. See the design notes.
            jank_call4 (applyGainVar, jank_box ("float*", samples), jank_integer_create (numSamples),
                        jank_real_create (startGain), jank_real_create (endGain));
        }

        float peak (const float* samples, int numSamples) override
        {
            return (float) jank_to_real (jank_call2 (peakVar, jank_box ("float*", samples),
                                                      jank_integer_create (numSamples)));
        }

        const char* getName() const override { return "jank"; }

    private:
        jank_object_ref dbToGainVar, applyGainVar, peakVar;
    };

    jank_object_ref lookup (const char* name)
    {
        return jank_deref (jank_var_intern_c ("jank-gain", name));
    }
}

std::unique_ptr<GainEngine> createJankGainEngine (const char* moduleFile, const char* includeDir, const char** errorMessage)
{
    // TODO(verify): the pch arguments of jank_init_dynamic_embedded are undocumented.
    if (jank_init_dynamic_embedded (true, nullptr, 0) != 0)
    {
        *errorMessage = "jank_init_dynamic_embedded failed";
        return nullptr;
    }

    jank_add_include_path (includeDir);
    jank_eval_file_c (moduleFile);

    return std::make_unique<JankGainEngine> (lookup ("db->gain"), lookup ("apply-gain!"), lookup ("peak"));
}

#else

std::unique_ptr<GainEngine> createJankGainEngine (const char*, const char*, const char** errorMessage)
{
    *errorMessage = "built without jank (set JANK_GAIN_JANK_LIBRARIES and JANK_GAIN_JANK_INCLUDE_DIR)";
    return nullptr;
}

#endif
