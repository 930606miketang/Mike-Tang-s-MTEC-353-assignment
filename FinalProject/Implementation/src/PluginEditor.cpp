#include "PluginEditor.h"

SimpleReverbAudioProcessorEditor::SimpleReverbAudioProcessorEditor(SimpleReverbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
        addAndMakeVisible(slider);

        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(label);
    };

    setupSlider(roomSlider, roomLabel, "Room Size");
    setupSlider(dampSlider, dampLabel, "Damping");
    setupSlider(wetSlider,  wetLabel,  "Wet");
    setupSlider(drySlider,  dryLabel,  "Dry");

    roomAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "roomSize", roomSlider);
    dampAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "damping",  dampSlider);
    wetAttachment  = std::make_unique<SliderAttachment>(audioProcessor.apvts, "wetLevel", wetSlider);
    dryAttachment  = std::make_unique<SliderAttachment>(audioProcessor.apvts, "dryLevel", drySlider);

    setSize(420, 190);
}

void SimpleReverbAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);

    g.setColour(juce::Colours::white);
    g.setFont(18.0f);
    g.drawFittedText("Simple JUCE Reverb", getLocalBounds().removeFromTop(32), juce::Justification::centred, 1);
}

void SimpleReverbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);
    area.removeFromTop(24);

    const int knobWidth = area.getWidth() / 4;

    auto layoutColumn = [&](juce::Slider& slider, juce::Label& label)
    {
        auto col = area.removeFromLeft(knobWidth).reduced(6);
        label.setBounds(col.removeFromTop(22));
        slider.setBounds(col);
    };

    layoutColumn(roomSlider, roomLabel);
    layoutColumn(dampSlider, dampLabel);
    layoutColumn(wetSlider,  wetLabel);
    layoutColumn(drySlider,  dryLabel);
}
