# JUCE + jank (proof of concept)

Calls JUCE from [jank](https://github.com/jank-lang/jank), a Clojure dialect hosted on LLVM/C++.
Status: **scaffold**. The bridge library builds and works from C++. The `.jank` file has not been run
against a real jank build (see [docs/Jank Integration Notes.md](../../docs/Jank%20Integration%20Notes.md)).

## Layout

- `bridge/` - a shared library (`jank_juce_bridge`) wrapping a few JUCE calls behind a JUCE-free header.
- `src/juce_hello.jank` - the example, which includes the header with `cpp/raw` and calls into it.
- `CMakeLists.txt` - builds the library and generates `run-juce-hello.sh` with the right jank flags.

## Build and run

Requires a jank install (alpha; needs LLVM 22, see jank's `compiler+runtime/doc/build.md`) on `PATH`.

    cmake -S examples/Jank -B build-jank -G Ninja -DJANK_EXECUTABLE=/path/to/jank
    cmake --build build-jank
    ./build-jank/run-juce-hello.sh

The generated script runs `jank -I <bridge dir> -L <lib dir> -l jank_juce_bridge --module-path src run-main juce-hello`.

## JankGain plug-in

`GainPlugin/` is a VST3 gain plug-in (one parameter, -60 to +12 dB, with a linear per-block gain ramp
to avoid zipper noise) whose algorithm lives in [`GainPlugin/jank/jank_gain.jank`](GainPlugin/jank/jank_gain.jank):

- `db->gain` is the gain law, `apply-gain!` runs the ramped multiply over a block, and `peak` measures it.
- The C++ processor talks to a `GainEngine` interface. `JankGainEngine.cpp` implements it by embedding
  jank through `jank/c_api.h` (`jank_eval_file_c`, `jank_var_intern_c`, `jank_call*`).
- Without jank the plug-in builds and runs an identical C++ engine (`NativeGainEngine.cpp`), and the
  editor-less engine tests pass, so the JUCE side is verifiable on any machine.

Build (native fallback):

    cmake -S examples/Jank/GainPlugin -B build-gain -G Ninja
    cmake --build build-gain
    ctest --test-dir build-gain

Build with jank embedded:

    cmake -S examples/Jank/GainPlugin -B build-gain -G Ninja \
        -DJANK_GAIN_JANK_INCLUDE_DIR=/path/to/jank/include/cpp \
        -DJANK_GAIN_JANK_LIBRARIES="/path/to/libjank.a;..."

Status: the native path builds (Linux, g++, Ninja) and its tests pass. The jank path has not been
compiled or run: the jank embedding API is undocumented and the library list, init arguments and the
`.jank` syntax are all unverified. Calling jank from `processBlock` allocates through jank's GC and is
**not real-time safe**; see the design notes.

Licensing: JUCE is AGPLv3 or commercial. See [LICENSE.md](../../LICENSE.md).
