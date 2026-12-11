#include "PluginEditor.h"

DukeNeuroX4AudioProcessorEditor::DukeNeuroX4AudioProcessorEditor(DukeNeuroX4AudioProcessor& p):AudioProcessorEditor(&p),processor(p)
{
    setSize(980,610);
    for(size_t i=0;i<knobs.size();++i){ knobs[i]=std::make_unique<Knob>(); addAndMakeVisible(*knobs[i]); attachments[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,ids[i],*knobs[i]); }
    mode.addItemList({"UP","DOWN","UP / DOWN","RANDOM","OCTAVE"},1); addAndMakeVisible(mode);
    modeAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"arpMode",mode);
    rate.addItemList({"1/4","1/8","1/8T","1/16","1/16T","1/32"},1); addAndMakeVisible(rate);
    rateAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"arpRate",rate);
    arp.setButtonText("ARP ENGINE"); addAndMakeVisible(arp); arpAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"arpOn",arp);
    startTimerHz(30);
}
void DukeNeuroX4AudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bg=juce::Colour(0xff080b09), panel=juce::Colour(0xff111713), edge=juce::Colour(0xff39452b), neon=juce::Colour(0xffd9ff00);
    g.fillAll(bg); g.setColour(neon); g.setFont(juce::Font(24.0f,juce::Font::bold)); g.drawText("DUKE  /  NEURO X4",24,12,420,34,juce::Justification::left);
    g.setColour(juce::Colours::grey); g.setFont(11); g.drawText("MODULAR MIDI + SOUND DESIGN INSTRUMENT     |     JUCE 8 / VST3",26,44,600,18,juce::Justification::left);
    auto box=[&](int x,int y,int w,int h,const juce::String& title){ g.setColour(panel); g.fillRoundedRectangle((float)x,(float)y,(float)w,(float)h,7); g.setColour(edge); g.drawRoundedRectangle((float)x,(float)y,(float)w,(float)h,7,1); g.setColour(neon); g.setFont(13.0f); g.drawText(title,x+12,y+8,w-24,18,juce::Justification::left); };
    box(20,76,460,235,"01  ARPA-X4  /  MIDI ARPEGGIATOR"); box(495,76,465,235,"02  NEUROFIELD  /  MODULATION MATRIX");
    box(20,326,300,258,"03  DRIFTCORE  /  TIMBRE MOTION"); box(335,326,300,258,"04  MODCURVE  /  ENVELOPE SHAPER"); box(650,326,310,258,"05  GATE LOOP  +  06  BITMORPH");
    g.setColour(juce::Colour(0xff718044)); g.setFont(10);
    g.drawText("UP  •  DOWN  •  PENDULUM  •  RANDOM  •  OCTAVE",34,106,420,16,juce::Justification::left);
    const juce::String names[15] = {"TEMPO","GATE","OCTAVES","LFO RATE","LFO DEPTH","ENV AMT","DRIFT","CURVE","SWING","STEPS","CRUSH","SR REDUCE","MIX","CUTOFF","OUTPUT"};
    const int labelX[15] = {35,125,215,305,395,510,600,690,780,870,35,125,215,335,425};
    const int labelY[15] = {163,163,163,163,163,198,198,198,198,198,408,408,408,408,408};
    for (int i=0;i<15;++i) { g.setColour(juce::Colours::lightgrey); g.setFont(9); g.drawText(names[i],labelX[i],labelY[i],70,12,juce::Justification::centred); }
    juce::Path wave; for(int x=0;x<420;++x){ float y=190.0f+std::sin((float)x*0.09f)*22.0f+std::sin((float)x*0.027f)*30.0f; if(x==0) wave.startNewSubPath(510.0f+x,y); else wave.lineTo(510.0f+x,y); }
    g.setColour(neon.withAlpha(0.9f)); g.strokePath(wave,juce::PathStrokeType(2.0f));
    g.setColour(juce::Colours::darkgrey); g.setFont(10); g.drawText("LFO 1  →  FILTER / PITCH / BIT DEPTH     •     ENVELOPE → MIX",510,280,420,16,juce::Justification::left);
    g.setColour(neon); g.drawText("REAL-TIME DSP ACTIVE",24,588,250,14,juce::Justification::left);
}
void DukeNeuroX4AudioProcessorEditor::resized()
{
    mode.setBounds(34,132,150,25); rate.setBounds(194,132,90,25); arp.setBounds(300,132,150,25);
    const int xs[]={35,125,215,305,395,510,600,690,780,870,35,125,215,335,425};
    const int ys[]={175,175,175,175,175,210,210,210,210,210,420,420,420,420,420};
    for(size_t i=0;i<knobs.size();++i) knobs[i]->setBounds(xs[i],ys[i],70,78);
}
void DukeNeuroX4AudioProcessorEditor::timerCallback(){ repaint(495,100,465,190); }
