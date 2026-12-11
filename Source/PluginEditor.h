#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DukeNeuroX4AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DukeNeuroX4AudioProcessorEditor(DukeNeuroX4AudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    struct Knob : juce::Slider { Knob(){ setSliderStyle(SliderStyle::RotaryHorizontalVerticalDrag); setTextBoxStyle(TextBoxBelow,false,64,16); setColour(rotarySliderFillColourId,juce::Colour(0xffd9ff00)); setColour(thumbColourId,juce::Colour(0xfff0ff4a)); setColour(textBoxTextColourId,juce::Colours::white); setColour(textBoxOutlineColourId,juce::Colours::transparentBlack); } };
    DukeNeuroX4AudioProcessor& processor;
    std::array<std::unique_ptr<Knob>,15> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,15> attachments;
    std::array<juce::String,15> ids{{"tempo","gate","octaves","lfoRate","lfoDepth","envAmount","drift","curve","swing","gateSteps","crush","sampleRate","mix","cutoff","output"}};
    juce::ComboBox mode, rate;
    juce::ToggleButton arp;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttach, rateAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> arpAttach;
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DukeNeuroX4AudioProcessorEditor)
};
