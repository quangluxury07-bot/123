#include "PluginProcessor.h"
#include "PluginEditor.h"

DukeNeuroX4AudioProcessor::DukeNeuroX4AudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "PARAMETERS", createParameters()) {}

juce::AudioProcessorValueTreeState::ParameterLayout DukeNeuroX4AudioProcessor::createParameters()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto choice = [&p](const char* id, const char* name, StringArray opts, int def) { p.push_back(std::make_unique<AudioParameterChoice>(id, name, opts, def)); };
    auto f = [&p](const char* id, const char* name, float lo, float hi, float def, float step=0.01f) { p.push_back(std::make_unique<AudioParameterFloat>(id, name, NormalisableRange<float>(lo,hi,step), def)); };
    auto b = [&p](const char* id, const char* name, bool def) { p.push_back(std::make_unique<AudioParameterBool>(id,name,def)); };
    choice("arpMode","Arp Mode",{"Up","Down","Up/Down","Random","Octave"},0);
    choice("arpRate","Sync Rate",{"1/4","1/8","1/8T","1/16","1/16T","1/32"},1);
    f("tempo","Tempo",40,240,120,1); f("gate","Gate",1,100,75,1); f("octaves","Octaves",1,4,2,1); b("arpOn","Arpeggiator",true);
    f("lfoRate","LFO Rate",0.05f,20,3,0.01f); f("lfoDepth","LFO Depth",0,1,0.35f); f("envAmount","Envelope Amount",0,1,0.3f);
    f("drift","Drift",0,1,0.15f); f("curve","Curve",0,1,0.5f); f("swing","Swing",0,0.5f,0.0f);
    f("gateSteps","Gate Steps",1,16,8,1); f("crush","Crush",1,16,4,1); f("sampleRate","Sample Rate",1000,44100,12000,100); f("mix","BitMorph Mix",0,1,0.25f);
    f("cutoff","Filter Cutoff",20,20000,12000,1); f("resonance","Resonance",0.1f,1,0.2f); f("output","Output",0,1,0.8f);
    return {p.begin(),p.end()};
}

void DukeNeuroX4AudioProcessor::prepareToPlay(double sr, int)
{
    sampleRateHz = sr; beatPosition = 0; lfoPhase = driftPhase = 0; samplesUntilStep = 0;
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass); filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filterL.prepare({sr, 512, 1}); filterR.prepare({sr, 512, 1});
    sampleHoldCounter = 0; sampleHeld = 0.0f;
    for (auto& v : voices) v = {};
}
void DukeNeuroX4AudioProcessor::releaseResources() {}
void DukeNeuroX4AudioProcessor::triggerVoice(int note, float velocity)
{
    auto* v = &*std::min_element(voices.begin(), voices.end(), [](const Voice& a,const Voice& b){ return (!a.active ? -1.0f : a.env) < (!b.active ? -1.0f : b.env); });
    v->note=note; v->phase=0; v->env=velocity; v->release=0; v->active=true;
}

void DukeNeuroX4AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const auto incoming = midi;
    midi.clear();

    const bool arpEnabled = get("arpOn") > 0.5f;
    double bpm = juce::jlimit(40.0, 240.0, (double)get("tempo"));
    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
            if (auto hostBpm = position->getBpm())
                bpm = juce::jlimit(20.0, 300.0, *hostBpm);

    static constexpr double beatDivisions[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    const int rateIndex = juce::jlimit(0, 5, (int)get("arpRate"));
    const double samplesPerStep = juce::jmax(1.0, sampleRateHz * 60.0 / bpm * beatDivisions[rateIndex]);
    const int gatePercent = juce::jlimit(1, 100, (int)get("gate"));
    const int octaveCount = juce::jlimit(1, 4, (int)get("octaves"));
    const int mode = juce::jlimit(0, 4, (int)get("arpMode"));

    auto rebuildArpNotes = [this, octaveCount, mode]()
    {
        arpNotes.clear();
        if (mode == 4)
        {
            for (int note : heldNotes)
                for (int octave = 0; octave < octaveCount; ++octave)
                    arpNotes.add(juce::jlimit(0, 127, note + 12 * octave));
        }
        else
        {
            for (int octave = 0; octave < octaveCount; ++octave)
                for (int note : heldNotes)
                    arpNotes.add(juce::jlimit(0, 127, note + 12 * octave));
            arpNotes.sort();
        }
        arpNotes.removeDuplicates(false);
    };

    auto chooseNote = [this, mode]() -> int
    {
        const int count = arpNotes.size();
        if (count == 0) return -1;
        if (mode == 3) return arpNotes.getReference(random.nextInt(count));
        if (mode == 1) return arpNotes.getReference(count - 1 - (arpIndex % count));
        if (mode == 2 && count > 1)
        {
            const int period = count * 2 - 2;
            const int position = arpIndex % period;
            const int index = position < count ? position : period - position;
            return arpNotes.getReference(index);
        }
        return arpNotes.getReference(arpIndex % count);
    };

    auto emitNoteOff = [this, &midi](int sampleOffset)
    {
        if (lastArpNote >= 0)
        {
            midi.addEvent(juce::MidiMessage::noteOff(1, lastArpNote), sampleOffset);
            lastArpNote = -1;
        }
    };

    juce::MidiBuffer::Iterator iterator(incoming);
    juce::MidiMessage inputMessage;
    int inputSample = 0;
    bool hasInput = iterator.getNextEvent(inputMessage, inputSample);

    if (!arpEnabled)
    {
        for (const auto metadata : incoming)
            midi.addEvent(metadata.getMessage(), metadata.samplePosition);
        heldNotes.clear();
        lastArpNote = -1;
        samplesUntilStep = 0;
    }

    for (int sample = 0; sample < numSamples; ++sample)
    {
        if (arpEnabled)
        {
            while (hasInput && inputSample <= sample)
            {
                if (inputMessage.isNoteOn())
                {
                    const int note = inputMessage.getNoteNumber();
                    if (!heldNotes.contains(note)) heldNotes.add(note);
                }
                else if (inputMessage.isNoteOff())
                    heldNotes.removeAllInstancesOf(inputMessage.getNoteNumber());
                else if (inputMessage.isAllNotesOff() || inputMessage.isAllSoundOff())
                    heldNotes.clear();
                else
                    midi.addEvent(inputMessage, sample);
                hasInput = iterator.getNextEvent(inputMessage, inputSample);
            }

            if (heldNotes.isEmpty())
            {
                emitNoteOff(sample);
                samplesUntilStep = 0;
                arpIndex = 0;
            }
            else
            {
                if (samplesUntilStep <= 0)
                {
                    emitNoteOff(sample);
                    rebuildArpNotes();
                    const int note = chooseNote();
                    if (note >= 0)
                    {
                        midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.85f), sample);
                        triggerVoice(note, 0.85f);
                        lastArpNote = note;
                        ++arpIndex;
                        const auto duration = (int64_t)juce::jmax(1.0, samplesPerStep * gatePercent / 100.0);
                        samplesUntilStep = (int64_t)juce::jmax(1.0, samplesPerStep);
                        noteGateRemaining = duration;
                    }
                }
                else
                    --samplesUntilStep;

                if (lastArpNote >= 0 && noteGateRemaining > 0)
                {
                    --noteGateRemaining;
                    if (noteGateRemaining == 0)
                        emitNoteOff(sample);
                }
            }
        }

        const float lfo = (float)(0.5 + 0.5 * std::sin(lfoPhase));
        lfoPhase += juce::MathConstants<double>::twoPi * get("lfoRate") / sampleRateHz;
        if (lfoPhase > juce::MathConstants<double>::twoPi) lfoPhase -= juce::MathConstants<double>::twoPi;
        driftPhase += 0.0007 + get("drift") * 0.002;
        const float driftMod = std::sin((float)driftPhase) * get("drift") * 0.012f;
        const float curveMod = std::pow(lfo, juce::jmap(get("curve"), 0.35f, 2.5f)) * get("envAmount");
        const int gateStep = (int)(beatPosition * juce::jmax(1.0f, get("gateSteps"))) % 16;
        gateValue = ((gateStep % 2) == 0 || gateStep < 2) ? 1.0f : 0.18f;
        float sum = 0.0f;
        for (auto& voice : voices)
        {
            if (!voice.active) continue;
            const double frequency = juce::MidiMessage::getMidiNoteInHertz(voice.note);
            voice.phase += juce::MathConstants<double>::twoPi * frequency / sampleRateHz;
            if (voice.phase > juce::MathConstants<double>::twoPi) voice.phase -= juce::MathConstants<double>::twoPi;
            voice.env *= 0.99996f;
            if (voice.env < 0.0005f) voice.active = false;
            const float oscillator = (float)std::sin(voice.phase);
            const float modulation = 1.0f + curveMod * 0.35f + driftMod;
            const float crushAmount = juce::jmax(1.0f, get("crush"));
            const float crushed = std::round(oscillator * crushAmount) / crushAmount;
            const float bit = juce::jmap(get("mix"), oscillator, crushed);
            sum += bit * voice.env * modulation * (arpEnabled ? gateValue : 1.0f);
        }
        const float output = std::tanh(sum * 2.2f) * get("output");
        const int holdPeriod = juce::jmax(1, (int)(sampleRateHz / juce::jlimit(1000.0f, 44100.0f, get("sampleRate"))));
        if (sampleHoldCounter-- <= 0) { sampleHeld = output; sampleHoldCounter = holdPeriod - 1; }
        const float rendered = sampleHeld;
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, sample, rendered);
        beatPosition += bpm / (60.0 * sampleRateHz);
    }

    filterL.setCutoffFrequency(get("cutoff")); filterR.setCutoffFrequency(get("cutoff"));
    filterL.setResonance(get("resonance")); filterR.setResonance(get("resonance"));
    juce::dsp::AudioBlock<float> block(buffer);
    if (buffer.getNumChannels() > 0) { auto left = block.getSingleChannelBlock(0); filterL.process(juce::dsp::ProcessContextReplacing<float>(left)); }
    if (buffer.getNumChannels() > 1) { auto right = block.getSingleChannelBlock(1); filterR.process(juce::dsp::ProcessContextReplacing<float>(right)); }
}

juce::AudioProcessorEditor* DukeNeuroX4AudioProcessor::createEditor(){ return new DukeNeuroX4AudioProcessorEditor(*this); }
void DukeNeuroX4AudioProcessor::getStateInformation(juce::MemoryBlock& dest){ auto s=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(s.createXml()); copyXmlToBinary(*xml,dest); }
void DukeNeuroX4AudioProcessor::setStateInformation(const void* data,int size){ std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size)); if(xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml)); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new DukeNeuroX4AudioProcessor(); }
