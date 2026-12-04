#include "PluginProcessor.h"

#include <juce_audio_utils/juce_audio_utils.h>

namespace
{
    constexpr auto gainParamId = "gain";

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        return { std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { gainParamId, 1 }, "Gain",
            juce::NormalisableRange<float> { -60.0f, 12.0f, 0.1f, 2.5f }, 0.0f,
            juce::AudioParameterFloatAttributes{}.withLabel ("dB")) };
    }

    std::unique_ptr<GainEngine> chooseEngine (juce::String& description)
    {
        const char* error = nullptr;
        const auto moduleFile = juce::String (JANK_GAIN_MODULE_FILE);
        const auto includeDir = juce::String (JANK_GAIN_INCLUDE_DIR);

        if (auto jank = createJankGainEngine (moduleFile.toRawUTF8(), includeDir.toRawUTF8(), &error))
        {
            description = "jank";
            return jank;
        }

        description = juce::String ("native C++ (jank unavailable: ") + error + ")";
        return createNativeGainEngine();
    }
}

struct JankGainProcessor::GainListener final : juce::AudioProcessorValueTreeState::Listener
{
    explicit GainListener (JankGainProcessor& o) : owner (o) {}
    void parameterChanged (const juce::String&, float) override { owner.triggerAsyncUpdate(); }
    JankGainProcessor& owner;
};

JankGainProcessor::JankGainProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout()),
      engine (chooseEngine (engineDescription))
{
    listener = std::make_unique<GainListener> (*this);
    apvts.addParameterListener (gainParamId, listener.get());
    updateTargetGain();
    currentGain = targetGain.load();
}

void JankGainProcessor::handleAsyncUpdate()
{
    updateTargetGain();
}

void JankGainProcessor::updateTargetGain()
{
    const auto db = apvts.getRawParameterValue (gainParamId)->load();
    targetGain.store (engine->dbToGain (db));
}

void JankGainProcessor::prepareToPlay (double, int)
{
    currentGain = targetGain.load();
}

bool JankGainProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet()
        && ! layouts.getMainOutputChannelSet().isDisabled();
}

void JankGainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto endGain = targetGain.load();
    auto blockPeak = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* samples = buffer.getWritePointer (channel);
        engine->applyGain (samples, numSamples, currentGain, endGain);
        blockPeak = juce::jmax (blockPeak, engine->peak (samples, numSamples));
    }

    currentGain = endGain;
    peakLevel.store (blockPeak);
}

juce::AudioProcessorEditor* JankGainProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

void JankGainProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void JankGainProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JankGainProcessor();
}
