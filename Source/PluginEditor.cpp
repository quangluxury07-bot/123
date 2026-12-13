#include "PluginEditor.h"

DukeNeuroX4AudioProcessorEditor::DukeNeuroX4AudioProcessorEditor(DukeNeuroX4AudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1100, 720);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        knobs[i] = std::make_unique<Knob>();
        addAndMakeVisible(*knobs[i]);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, ids[i], *knobs[i]);
    }
    filterType.addItemList({"LOW PASS","HIGH PASS","BAND PASS"}, 1);
    playMode.addItemList({"ONE SHOT","LOOP"}, 1);
    performance.addItemList({"MONO","POLY","LEGATO"}, 1);
    distortion.addItemList({"OFF","SOFT CLIP","HARD CLIP","FOLD","BIT CRUSH"}, 1);
    for (auto* c : { &filterType, &playMode, &performance, &distortion }) addAndMakeVisible(*c);
    filterAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"filterType",filterType);
    playAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"playMode",playMode);
    perfAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"performance",performance);
    distAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"distType",distortion);
    tremolo.setButtonText("TREMOLO"); addAndMakeVisible(tremolo);
    tremoloAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"tremolo",tremolo);
    loadButton.setColour(juce::TextButton::buttonColourId,juce::Colour(0xffb8ff35));
    loadButton.setColour(juce::TextButton::textColourOffId,juce::Colour(0xff101510));
    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser>("Choose an audio sample",juce::File{},"*.wav;*.aif;*.aiff;*.flac;*.ogg");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();
                if (file.existsAsFile() && processor.loadSample(file)) sampleLabel.setText(file.getFileName(),juce::dontSendNotification);
            });
    };
    addAndMakeVisible(loadButton);
    sampleLabel.setText(processor.getSampleName(),juce::dontSendNotification);
    sampleLabel.setColour(juce::Label::textColourId,juce::Colours::white);
    sampleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(sampleLabel);
}

void DukeNeuroX4AudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bg=juce::Colour(0xff080d0a), panel=juce::Colour(0xff111a14), edge=juce::Colour(0xff344a35), neon=juce::Colour(0xffb8ff35);
    g.fillAll(bg);
    g.setColour(neon); g.setFont(juce::Font(27.0f,juce::Font::bold));
    g.drawText("DUKE  /  NEURO X4",24,14,500,36,juce::Justification::left);
    g.setColour(juce::Colour(0xff91a38f)); g.setFont(11.0f);
    g.drawText("SAMPLE-BASED SYNTHESIZER  •  PERFORMANCE  •  MODULATION  •  FX",26,49,700,18,juce::Justification::left);
    auto panelBox=[&](juce::Rectangle<int> r,const juce::String& title)
    {
        g.setColour(panel); g.fillRoundedRectangle(r.toFloat(),9.0f);
        g.setColour(edge); g.drawRoundedRectangle(r.toFloat(),9.0f,1.0f);
        g.setColour(neon); g.setFont(14.0f); g.drawText(title,r.getX()+14,r.getY()+9,r.getWidth()-28,20,juce::Justification::left);
    };
    panelBox({20,82,1060,132},"01  SAMPLE ENGINE");
    panelBox({20,228,520,206},"02  ENVELOPE  /  ADSR");
    panelBox({556,228,524,206},"03  FILTER  /  PERFORMANCE");
    panelBox({20,448,520,244},"04  MODULATION  /  VARIATION");
    panelBox({556,448,524,244},"05  DISTORTION  /  STEREO");
    g.setColour(juce::Colour(0xff5c8763)); g.setFont(10.0f);
    g.drawText("DROP AUDIO FILE HERE OR LOAD SAMPLE",40,119,300,16,juce::Justification::left);
    g.setColour(neon.withAlpha(0.8f));
    juce::Path waveform;
    for (int x=0;x<970;++x)
    {
        const float env=0.18f+0.82f*std::sin(juce::MathConstants<float>::pi*(float)x/970.0f);
        const float y=169.0f+std::sin((float)x*0.11f)*env*18.0f+std::sin((float)x*0.031f)*env*9.0f;
        if(x==0) waveform.startNewSubPath(80.0f+x,y); else waveform.lineTo(80.0f+x,y);
    }
    g.strokePath(waveform,juce::PathStrokeType(1.7f));
    g.setColour(juce::Colours::grey); g.setFont(10.0f);
    g.drawText("ADSR",42,257,90,14,juce::Justification::left);
    g.drawText("FILTER TYPE",574,257,110,14,juce::Justification::left);
    g.drawText("PLAYBACK / VOICES",574,346,160,14,juce::Justification::left);
    g.drawText("LFO / TREMOLO / RANDOM VARIATION",42,477,300,14,juce::Justification::left);
    g.drawText("SATURATION / DRIVE / WIDTH",578,477,260,14,juce::Justification::left);
    g.setColour(neon); g.setFont(10.0f); g.drawText("MIDI READY  •  VST3 64-BIT",24,699,300,14,juce::Justification::left);
}

void DukeNeuroX4AudioProcessorEditor::resized()
{
    loadButton.setBounds(40,145,125,34); sampleLabel.setBounds(180,151,850,24);
    const int x1[]={38,148,258,368};
    for(int i=0;i<4;++i) knobs[(size_t)i]->setBounds(x1[i],286,90,108);
    filterType.setBounds(574,279,180,28);
    knobs[4]->setBounds(770,277,105,120); knobs[5]->setBounds(900,277,105,120);
    performance.setBounds(574,365,125,27); playMode.setBounds(710,365,125,27);
    knobs[6]->setBounds(870,350,90,110); knobs[7]->setBounds(970,350,90,110);
    const int modX[]={38,145,252,359};
    for(int i=0;i<4;++i) knobs[(size_t)(10+i)]->setBounds(modX[i],504,90,112);
    knobs[14]->setBounds(465,500,65,100); knobs[15]->setBounds(465,595,65,90);
    tremolo.setBounds(40,640,120,24);
    distortion.setBounds(574,498,160,28);
    knobs[12]->setBounds(750,505,90,110); knobs[13]->setBounds(850,505,90,110);
    knobs[8]->setBounds(950,505,90,110); knobs[9]->setBounds(950,605,90,80);
    knobs[16]->setBounds(575,605,80,80); knobs[17]->setBounds(665,605,80,80);
    knobs[18]->setBounds(755,605,80,80); knobs[19]->setBounds(850,605,80,80);
}
