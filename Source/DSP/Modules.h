#pragma once
#include <juce_dsp/juce_dsp.h>
using Block = juce::dsp::AudioBlock<float>;
using Ctx = juce::dsp::ProcessContextReplacing<float>;

struct Eq {
    using Band = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Band band[4]; double sr = 44100;
    void prepare(const juce::dsp::ProcessSpec& s) { sr = s.sampleRate; set(0,0,0,0); for (auto& b : band) b.prepare(s); }
    void set(float lo, float mid, float hi, float air) {
        using C = juce::dsp::IIR::ArrayCoefficients<float>; auto g = [](float d) { return juce::Decibels::decibelsToGain(d); };
        *band[0].state = C::makeLowShelf(sr, 100, 0.7f, g(lo));
        *band[1].state = C::makePeakFilter(sr, 1000, 0.8f, g(mid));
        *band[2].state = C::makePeakFilter(sr, 4000, 0.8f, g(hi));
        *band[3].state = C::makeHighShelf(sr, 10000, 0.7f, g(air));
    }
    void process(Ctx& c) { for (auto& b : band) b.process(c); }
};

struct Reverb {
    juce::dsp::Reverb rv; juce::dsp::DelayLine<float> pre { 96000 }; juce::AudioBuffer<float> wet; double sr = 44100;
    void prepare(const juce::dsp::ProcessSpec& s) { sr = s.sampleRate; pre.setMaximumDelayInSamples((int) (sr * 0.25)); pre.prepare(s); rv.prepare(s); wet.setSize((int) s.numChannels, (int) s.maximumBlockSize); }
    void process(Block b, float decay, float preMs, float mix) {
        auto w = Block(wet).getSubBlock(0, b.getNumSamples()); w.copyFrom(b);
        pre.setDelay((float) (preMs * 0.001 * sr)); Ctx c(w); pre.process(c);
        juce::dsp::Reverb::Parameters p; p.roomSize = juce::jlimit(0.0f, 1.0f, decay / 5.0f); p.wetLevel = 0.33f; p.dryLevel = 0; rv.setParameters(p); rv.process(c);
        b.multiplyBy(1.0f - mix); b.addProductOf(w, mix);
    }
};

struct Delay {
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line; juce::SmoothedValue<float> time; double sr = 44100;
    void prepare(const juce::dsp::ProcessSpec& s) { sr = s.sampleRate; line.setMaximumDelayInSamples((int) (sr * 4)); line.prepare(s); time.reset(sr, 0.1); time.setCurrentAndTargetValue((float) sr * 0.5f); }
    void process(Block b, float seconds, float fb, float mix) {
        time.setTargetValue((float) (juce::jmin(seconds, 3.9f) * sr));
        for (size_t i = 0; i < b.getNumSamples(); ++i) {
            auto d = time.getNextValue();
            for (size_t ch = 0; ch < b.getNumChannels(); ++ch) {
                auto x = b.getSample((int) ch, (int) i); auto y = line.popSample((int) ch, d);
                line.pushSample((int) ch, x + y * fb); b.setSample((int) ch, (int) i, x + y * mix);
            }
        }
    }
};
