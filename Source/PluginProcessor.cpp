#include "PluginProcessor.h"
static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto f = [&](const char* id, const char* n, float a, float b, float d) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1}, n, a, b, d)); };
    for (auto id : { "eqOn", "compOn", "revOn", "dlyOn", "limOn" }) l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1}, id, true));
    f("low","Low",-12,12,0); f("mid","Mid",-12,12,2.5f); f("high","High",-12,12,3); f("air","Air",-12,12,2);
    f("thr","Threshold",-48,0,-14); f("ratio","Ratio",1,20,3); f("att","Attack",0.1f,100,5); f("rel","Release",10,1000,100);
    f("decay","Decay",0.2f,5,1.8f); f("pre","Pre-Delay",0,200,20); f("rmix","Rev Mix",0,1,0.35f);
    f("beats","Time (beats)",0.25f,2,1); f("fb","Feedback",0,0.9f,0.4f); f("dmix","Delay Mix",0,1,0.3f);
    f("lthr","Lim Threshold",-24,0,-0.1f); f("lrel","Lim Release",1,500,50); f("ceil","Ceiling",-12,0,-0.1f);
    return l;
}
Plugin::Plugin() : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo()).withOutput("Out", juce::AudioChannelSet::stereo())), state(*this, nullptr, "STATE", layout()) {}
void Plugin::prepareToPlay(double sr, int n) {
    juce::dsp::ProcessSpec s { sr, (juce::uint32) n, (juce::uint32) getTotalNumOutputChannels() };
    eq.prepare(s); comp.prepare(s); reverb.prepare(s); delay.prepare(s); lim.prepare(s);
}
void Plugin::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd; Block all(buf); const auto max = (size_t) reverb.wet.getNumSamples();
    double bpm = 120; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) if (auto t = p->getBpm()) bpm = *t;
    eq.set(v("low"), v("mid"), v("high"), v("air"));
    comp.setThreshold(v("thr")); comp.setRatio(v("ratio")); comp.setAttack(v("att")); comp.setRelease(v("rel"));
    lim.setThreshold(v("lthr")); lim.setRelease(v("lrel"));
    for (size_t pos = 0; max > 0 && pos < all.getNumSamples(); pos += max) {
        auto b = all.getSubBlock(pos, juce::jmin(max, all.getNumSamples() - pos)); Ctx c(b);
        if (v("eqOn") > 0.5f) eq.process(c);
        if (v("compOn") > 0.5f) comp.process(c);
        if (v("dlyOn") > 0.5f) delay.process(b, (float) (v("beats") * 60.0 / bpm), v("fb"), v("dmix"));
        if (v("revOn") > 0.5f) reverb.process(b, v("decay"), v("pre"), v("rmix"));
        if (v("limOn") > 0.5f) { lim.process(c); auto g = juce::Decibels::decibelsToGain(v("ceil"));
            for (size_t ch = 0; ch < b.getNumChannels(); ++ch) juce::FloatVectorOperations::clip(b.getChannelPointer(ch), b.getChannelPointer(ch), -g, g, (int) b.getNumSamples()); }
    }
}
void Plugin::getStateInformation(juce::MemoryBlock& d) { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
void Plugin::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName("STATE")) state.replaceState(juce::ValueTree::fromXml(*x)); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Plugin(); }
