#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <memory>

/**
 * @brief Lightweight rotary control interface bound to APVTS parameters.
 */
class SimpleReverbAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SimpleReverbAudioProcessorEditor(SimpleReverbAudioProcessor&);
    ~SimpleReverbAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    SimpleReverbAudioProcessor& audioProcessor;

    juce::Slider roomSlider, dampSlider, wetSlider, drySlider;
    juce::Label  roomLabel,  dampLabel,  wetLabel,  dryLabel;

    std::unique_ptr<SliderAttachment> roomAttachment;
    std::unique_ptr<SliderAttachment> dampAttachment;
    std::unique_ptr<SliderAttachment> wetAttachment;
    std::unique_ptr<SliderAttachment> dryAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleReverbAudioProcessorEditor)
};
