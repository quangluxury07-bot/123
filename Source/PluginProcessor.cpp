#include "PluginProcessor.h"
#include "PluginEditor.h"

DukeNeuroX4AudioProcessor::DukeNeuroX4AudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "PARAMETERS", createParameters())
{
    formatManager.registerBasicFormats();
}

juce::AudioProcessorValueTreeState::ParameterLayout DukeNeuroX4AudioProcessor::createParameters()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto f = [&p](const char* id, const char* name, float lo, float hi, float def, float step = 0.01f)
    { p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, name, NormalisableRange<float>(lo, hi, step), def)); };
    auto c = [&p](const char* id, const char* name, StringArray values, int def)
    { p.push_back(std::make_unique<AudioParameterChoice>(ParameterID{id, 1}, name, values, def)); };
    auto b = [&p](const char* id, const char* name, bool def)
    { p.push_back(std::make_unique<AudioParameterBool>(ParameterID{id, 1}, name, def)); };

    f("attack","Attack",0.001f,5.0f,0.01f); f("decay","Decay",0.001f,5.0f,0.25f);
    f("sustain","Sustain",0.0f,1.0f,0.8f); f("release","Release",0.005f,8.0f,0.35f);
    c("filterType","Filter Type",{"Low Pass","High Pass","Band Pass"},0);
    f("cutoff","Cutoff",20.0f,20000.0f,16000.0f,1.0f); f("resonance","Resonance",0.1f,1.0f,0.25f);
    c("playMode","Playback",{"One Shot","Loop"},0); f("gain","Sample Gain",0.0f,1.5f,0.8f);
    c("performance","Performance",{"Mono","Poly","Legato"},1);
    f("voices","Voices",1.0f,16.0f,8.0f,1.0f); f("unison","Unison",1.0f,8.0f,1.0f,1.0f);
    f("detune","Detune",0.0f,50.0f,8.0f); f("variation","Variation",0.0f,1.0f,0.15f);
    f("stereo","Stereo Width",0.0f,2.0f,1.0f); c("distType","Distortion",{"Off","Soft Clip","Hard Clip","Fold","Bit Crush"},0);
    f("drive","Drive",0.0f,24.0f,3.0f); f("distMix","Dist Mix",0.0f,1.0f,0.0f);
    f("lfoRate","LFO Rate",0.05f,20.0f,3.0f); f("lfoDepth","LFO Depth",0.0f,1.0f,0.0f);
    f("tempo","Tempo",40.0f,240.0f,120.0f,0.1f);
    f("gate","Gate",1.0f,100.0f,80.0f,1.0f);
    f("octaves","Octaves",1.0f,4.0f,2.0f,1.0f);
    f("mix","Mix",0.0f,1.0f,1.0f);
    b("tremolo","Tremolo",false);
    return {p.begin(), p.end()};
}

void DukeNeuroX4AudioProcessor::prepareToPlay(double sr, int)
{
    currentSampleRate = sr;
    filterL.prepare({sr, 512, 1}); filterR.prepare({sr, 512, 1});
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    lfoPhase = 0.0;
    for (auto& v : voices) { v.envelope.setSampleRate(sr); v.active = false; }
}
void DukeNeuroX4AudioProcessor::releaseResources() {}

bool DukeNeuroX4AudioProcessor::loadSample(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0) return false;
    const int channels = (int)juce::jlimit<int64_t>(1, 2, reader->numChannels);
    const int length = (int)juce::jmin<int64_t>(reader->lengthInSamples, (int64_t)reader->sampleRate * 120);
    juce::AudioBuffer<float> loaded(channels, length);
    if (!reader->read(&loaded, 0, length, 0, true, channels > 1)) return false;
    {
        const juce::ScopedLock lock(sampleLock);
        sampleData = std::move(loaded);
        sourceSampleRate = reader->sampleRate;
        sampleFile = file;
    }
    for (auto& v : voices) v.active = false;
    return true;
}

juce::String DukeNeuroX4AudioProcessor::getSampleName() const
{
    const juce::ScopedLock lock(sampleLock);
    return sampleFile.existsAsFile() ? sampleFile.getFileName() : "NO SAMPLE LOADED";
}

float DukeNeuroX4AudioProcessor::readSample(int channel, int position) const
{
    const int ch = juce::jmin(channel, sampleData.getNumChannels() - 1);
    if (ch < 0 || position < 0 || position >= sampleData.getNumSamples()) return 0.0f;
    return sampleData.getSample(ch, position);
}

void DukeNeuroX4AudioProcessor::noteOn(int note, float velocity)
{
    const int performance = (int)get("performance");
    if (performance != 1)
        for (auto& v : voices) if (v.active) { v.envelope.noteOff(); if (performance == 0) v.active = false; }
    auto it = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return !v.active; });
    if (it == voices.end()) it = std::min_element(voices.begin(), voices.end(), [](const Voice& a, const Voice& b) { return a.envelope.getCurrentValue() < b.envelope.getCurrentValue(); });
    auto& v = *it;
    v.note = note; v.position = 0.0; v.velocity = velocity; v.active = true;
    v.increment = juce::MidiMessage::getMidiNoteInHertz(note) / juce::MidiMessage::getMidiNoteInHertz(60) * sourceSampleRate / currentSampleRate;
    juce::ADSR::Parameters env { get("attack"), get("decay"), get("sustain"), get("release") };
    v.envelope.setParameters(env); v.envelope.noteOn();
}
void DukeNeuroX4AudioProcessor::noteOff(int note)
{
    for (auto& v : voices) if (v.active && v.note == note) v.envelope.noteOff();
}

void DukeNeuroX4AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const juce::ScopedLock sampleGuard(sampleLock);
    juce::ADSR::Parameters env { get("attack"), get("decay"), get("sustain"), get("release") };
    for (auto& v : voices) v.envelope.setParameters(env);

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn()) noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (auto& v : voices) v.envelope.noteOff();
    }
    midi.clear();

    const int filterMode = (int)get("filterType");
    const auto type = filterMode == 1 ? juce::dsp::StateVariableTPTFilterType::highpass :
                      filterMode == 2 ? juce::dsp::StateVariableTPTFilterType::bandpass :
                                        juce::dsp::StateVariableTPTFilterType::lowpass;
    filterL.setType(type); filterR.setType(type);
    filterL.setCutoffFrequency(get("cutoff")); filterR.setCutoffFrequency(get("cutoff"));
    filterL.setResonance(get("resonance")); filterR.setResonance(get("resonance"));

    const int sampleLength = sampleData.getNumSamples();
    const int mode = (int)get("distType");
    const float drive = juce::Decibels::decibelsToGain(get("drive"));
    const float wet = get("distMix"), width = get("stereo"), outputGain = get("gain");
    const float lfoDepth = get("lfoDepth");
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float left = 0.0f, right = 0.0f;
        for (auto& v : voices)
        {
            if (!v.active) continue;
            float sL = 0.0f, sR = 0.0f;
            if (sampleLength > 0)
            {
                const int index = (int)v.position;
                if (index >= sampleLength)
                {
                    if ((int)get("playMode") == 1) v.position = std::fmod(v.position, (double)sampleLength);
                    else { v.active = false; continue; }
                }
                const int safeIndex = juce::jlimit(0, sampleLength - 1, (int)v.position);
                sL = readSample(0, safeIndex); sR = readSample(sampleData.getNumChannels() > 1 ? 1 : 0, safeIndex);
                v.position += v.increment;
            }
            else
            {
                const float osc = std::sin((float)(v.position * juce::MathConstants<double>::twoPi * 440.0 / currentSampleRate));
                sL = sR = osc; v.position += juce::MidiMessage::getMidiNoteInHertz(v.note) / 440.0;
            }
            const float e = v.envelope.getNextSample() * v.velocity;
            left += sL * e; right += sR * e;
            if (!v.envelope.isActive()) v.active = false;
        }
        const float lfo = 1.0f - lfoDepth * (0.5f + 0.5f * std::sin((float)lfoPhase));
        lfoPhase += juce::MathConstants<double>::twoPi * get("lfoRate") / currentSampleRate;
        if (lfoPhase > juce::MathConstants<double>::twoPi) lfoPhase -= juce::MathConstants<double>::twoPi;
        if (get("tremolo") > 0.5f) { left *= lfo; right *= lfo; }
        const float mid = (left + right) * 0.5f, side = (left - right) * 0.5f * width;
        left = mid + side; right = mid - side;
        auto shape = [mode, drive](float x)
        {
            x *= drive;
            if (mode == 1) return std::tanh(x);
            if (mode == 2) return juce::jlimit(-1.0f, 1.0f, x);
            if (mode == 3) return std::sin(x);
            if (mode == 4) return std::round(x * 16.0f) / 16.0f;
            return x;
        };
        if (mode != 0) { left = juce::jmap(wet, left, shape(left)); right = juce::jmap(wet, right, shape(right)); }
        left = filterL.processSample(0, left) * outputGain;
        right = filterR.processSample(0, right) * outputGain;
        buffer.setSample(0, i, left);
        if (buffer.getNumChannels() > 1) buffer.setSample(1, i, right);
    }
}

juce::AudioProcessorEditor* DukeNeuroX4AudioProcessor::createEditor() { return new DukeNeuroX4AudioProcessorEditor(*this); }
void DukeNeuroX4AudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    { const juce::ScopedLock lock(sampleLock); xml->setAttribute("samplePath", sampleFile.getFullPathName()); }
    copyXmlToBinary(*xml, dest);
}
void DukeNeuroX4AudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
    {
        const auto path = xml->getStringAttribute("samplePath");
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
        if (path.isNotEmpty()) loadSample(juce::File(path));
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DukeNeuroX4AudioProcessor(); }
