#pragma once
#include <JuceHeader.h>

class DukeNeuroX4AudioProcessor final : public juce::AudioProcessor
{
public:
    DukeNeuroX4AudioProcessor();
    ~DukeNeuroX4AudioProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DUKE NEURO X4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double get tailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    struct Voice { double phase = 0.0; float env = 0.0f; float release = 0.0f; int note = -1; bool active = false; };
    std::array<Voice, 16> voices{};
    juce::Array<int> heldNotes;
    juce::Array<int> arpNotes;
    double sampleRateHz = 44100.0, beatPosition = 0.0, lfoPhase = 0.0, driftPhase = 0.0;
    int arpIndex = 0, stepIndex = 0, lastArpNote = -1;
    int64_t samplesUntilStep = 0, noteGateRemaining = 0;
    juce::Random random;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    int sampleHoldCounter = 0;
    float sampleHeld = 0.0f;
    float curveValue = 0.0f, gateValue = 0.0f;
    float get(const char* id) const { return parameters.getRawParameterValue(id)->load(); }
    void triggerVoice(int note, float velocity);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DukeNeuroX4AudioProcessor)
};
