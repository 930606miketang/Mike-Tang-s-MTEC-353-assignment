#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <memory>
#include <vector>

SimpleReverbAudioProcessor::SimpleReverbAudioProcessor()
    : AudioProcessor(BusesProperties()
#if !JucePlugin_IsMidiEffect
#if !JucePlugin_IsSynth
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
                         ),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    roomSizeParam = apvts.getRawParameterValue("roomSize");
    dampingParam  = apvts.getRawParameterValue("damping");
    wetLevelParam = apvts.getRawParameterValue("wetLevel");
    dryLevelParam = apvts.getRawParameterValue("dryLevel");
}

juce::AudioProcessorValueTreeState::ParameterLayout SimpleReverbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "roomSize", 1 }, "Room Size",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "damping", 1 }, "Damping",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "wetLevel", 1 }, "Wet",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.35f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dryLevel", 1 }, "Dry",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.7f));

    return { params.begin(), params.end() };
}

void SimpleReverbAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const double safeSampleRate = std::max(sampleRate, 8000.0);
    const juce::uint32 safeBlockSize = static_cast<juce::uint32>(std::max(samplesPerBlock, 1));
    const juce::uint32 numChannels = static_cast<juce::uint32>(std::max(getTotalNumOutputChannels(), 1));

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = safeSampleRate;
    spec.maximumBlockSize = safeBlockSize;
    spec.numChannels = numChannels;

    reverb.prepare(spec);
    reverb.reset();
}

bool SimpleReverbAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void SimpleReverbAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0)
        return;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const float rawRoom = (roomSizeParam != nullptr) ? roomSizeParam->load() : 0.5f;
    const float rawDamp = (dampingParam  != nullptr) ? dampingParam->load()  : 0.5f;
    const float rawWet  = (wetLevelParam != nullptr) ? wetLevelParam->load() : 0.35f;
    const float rawDry  = (dryLevelParam != nullptr) ? dryLevelParam->load() : 0.7f;

    reverbParams.roomSize   = std::clamp(rawRoom, 0.0f, 1.0f);
    reverbParams.damping    = std::clamp(rawDamp, 0.0f, 1.0f);
    reverbParams.wetLevel   = std::clamp(rawWet,  0.0f, 1.0f);
    reverbParams.dryLevel   = std::clamp(rawDry,  0.0f, 1.0f);
    reverbParams.width      = 1.0f;
    reverbParams.freezeMode = 0.0f;

    reverb.setParameters(reverbParams);

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    reverb.process(context);
}

juce::AudioProcessorEditor* SimpleReverbAudioProcessor::createEditor()
{
    return new SimpleReverbAudioProcessorEditor(*this);
}

void SimpleReverbAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void SimpleReverbAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleReverbAudioProcessor();
}
