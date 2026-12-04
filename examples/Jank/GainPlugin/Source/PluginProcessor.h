#pragma once

#include <atomic>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>

#include "GainEngine.h"

class JankGainProcessor final : public juce::AudioProcessor,
                                private juce::AsyncUpdater
{
public:
    JankGainProcessor();
    ~JankGainProcessor() override { cancelPendingUpdate(); apvts.removeParameterListener ("gain", listener.get()); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                         { return true; }

    const juce::String getName() const override             { return "JankGain"; }
    bool acceptsMidi() const override                       { return false; }
    bool producesMidi() const override                      { return false; }
    double getTailLengthSeconds() const override            { return 0.0; }

    int getNumPrograms() override                           { return 1; }
    int getCurrentProgram() override                        { return 0; }
    void setCurrentProgram (int) override                   {}
    const juce::String getProgramName (int) override        { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Which implementation is running, for display in the editor.
    juce::String getEngineDescription() const { return engineDescription; }
    float getPeak() const                     { return peakLevel.load(); }

private:
    void updateTargetGain();
    void handleAsyncUpdate() override;

    // dbToGain runs on the message thread only: hosts may report parameter changes from any thread,
    // so the listener just triggers an async update.
    struct GainListener;
    std::unique_ptr<GainEngine> engine;
    std::unique_ptr<juce::AudioProcessorValueTreeState::Listener> listener;
    juce::String engineDescription;

    std::atomic<float> targetGain { 1.0f };
    std::atomic<float> peakLevel { 0.0f };
    float currentGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JankGainProcessor)
};
