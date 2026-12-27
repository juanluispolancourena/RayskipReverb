#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Modules.h"
struct Plugin : juce::AudioProcessor {
    Plugin();
    juce::AudioProcessorValueTreeState state;
    void prepareToPlay(double, int) override; void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& l) const override { auto o = l.getMainOutputChannelSet(); return o == l.getMainInputChannelSet() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()); }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Reverb Regueton y Dembow"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;
    float v(const char* id) const { return state.getRawParameterValue(id)->load(); }
    Eq eq; juce::dsp::Compressor<float> comp; Reverb reverb; Delay delay; juce::dsp::Limiter<float> lim;
};
