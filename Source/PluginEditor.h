#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DukeNeuroX4AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DukeNeuroX4AudioProcessorEditor(DukeNeuroX4AudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    struct Knob : juce::Slider
    {
        Knob()
        {
            setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            setTextBoxStyle(Slider::TextBoxBelow, false, 62, 17);
            setColour(Slider::rotarySliderFillColourId, juce::Colour(0xffb8ff35));
            setColour(Slider::thumbColourId, juce::Colour(0xffe2ff9b));
            setColour(Slider::textBoxTextColourId, juce::Colours::white);
            setColour(Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour(Slider::textBoxBackgroundColourId, juce::Colour(0xff101710));
        }
    };
    DukeNeuroX4AudioProcessor& processor;
    std::array<std::unique_ptr<Knob>, 20> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 20> attachments;
    std::array<juce::String, 20> ids {{
        "attack","decay","sustain","release","cutoff","resonance","gain","voices","unison","detune",
        "variation","stereo","drive","distMix","lfoRate","lfoDepth","tempo","gate","octaves","mix"
    }};
    std::array<juce::String, 20> labels {{
        "ATTACK","DECAY","SUSTAIN","RELEASE","CUTOFF","RESONANCE","GAIN","VOICES","UNISON","DETUNE",
        "VARIATION","STEREO","DRIVE","DIST MIX","LFO RATE","LFO DEPTH","TEMPO","GATE","OCTAVES","MIX"
    }};
    juce::ComboBox filterType, playMode, performance, distortion;
    juce::ToggleButton tremolo;
    juce::TextButton loadButton { "LOAD SAMPLE" };
    juce::Label sampleLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterAttach, playAttach, perfAttach, distAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tremoloAttach;
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DukeNeuroX4AudioProcessorEditor)
};
