# JankGain: a gain plug-in whose gain law and block processing are written in jank.
#
# Without jank the plug-in still builds and falls back to an equivalent C++ implementation, which
# also lets the project be tested without an LLVM 22 toolchain. See ../README.md.

cmake_minimum_required(VERSION 3.22)

project(JANK_GAIN_PLUGIN VERSION 0.0.1 LANGUAGES C CXX)

if(NOT TARGET juce::juce_core)
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../.. JUCE)
endif()

set(JANK_GAIN_JANK_INCLUDE_DIR "" CACHE PATH "Directory containing jank/c_api.h (enables the jank engine)")
set(JANK_GAIN_JANK_LIBRARIES "" CACHE STRING "jank runtime libraries to link (enables the jank engine)")
set(JANK_GAIN_FORMATS VST3 CACHE STRING "Plug-in formats to build")

juce_add_plugin(JankGain
    COMPANY_NAME "JUCE Examples"
    PLUGIN_MANUFACTURER_CODE Jnkx
    PLUGIN_CODE Jgan
    FORMATS ${JANK_GAIN_FORMATS}
    PRODUCT_NAME "JankGain")

target_sources(JankGain PRIVATE
    Source/NativeGainEngine.cpp
    Source/JankGainEngine.cpp
    Source/PluginProcessor.cpp)

target_include_directories(JankGain PRIVATE Source)

target_compile_definitions(JankGain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JANK_GAIN_MODULE_FILE="${CMAKE_CURRENT_LIST_DIR}/jank/jank_gain.jank"
    JANK_GAIN_INCLUDE_DIR="${CMAKE_CURRENT_LIST_DIR}/Source")

if(JANK_GAIN_JANK_INCLUDE_DIR AND JANK_GAIN_JANK_LIBRARIES)
    target_compile_definitions(JankGain PRIVATE JANK_GAIN_HAS_JANK=1)
    target_include_directories(JankGain PRIVATE ${JANK_GAIN_JANK_INCLUDE_DIR})
    target_link_libraries(JankGain PRIVATE ${JANK_GAIN_JANK_LIBRARIES})
endif()

target_link_libraries(JankGain
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Engine tests need neither JUCE nor jank.
enable_testing()
add_executable(GainEngineTest tests/GainEngineTest.cpp Source/NativeGainEngine.cpp)
add_test(NAME GainEngineTest COMMAND GainEngineTest)
