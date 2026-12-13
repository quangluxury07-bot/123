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
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    bool loadSample(const juce::File& file);
    juce::String getSampleName() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    struct Voice
    {
        int note = -1;
        double position = 0.0, increment = 1.0;
        float velocity = 0.0f;
        bool active = false;
        juce::ADSR envelope;
    };
    juce::AudioFormatManager formatManager;
    juce::AudioBuffer<float> sampleData;
    juce::CriticalSection sampleLock;
    juce::File sampleFile;
    double sourceSampleRate = 44100.0, currentSampleRate = 44100.0;
    std::array<Voice, 16> voices;
    size_t nextVoiceToSteal = 0;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    double lfoPhase = 0.0;
    juce::Random random;
    float readSample(int channel, int position) const;
    float get(const char* id) const
    {
        const auto* value = parameters.getRawParameterValue(id);
        jassert(value != nullptr);
        return value != nullptr ? value->load() : 0.0f;
    }
    void noteOn(int note, float velocity);
    void noteOff(int note);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DukeNeuroX4AudioProcessor)
};
