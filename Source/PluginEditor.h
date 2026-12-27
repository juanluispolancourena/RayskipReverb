#pragma once
#include "PluginProcessor.h"
#include <BinaryData.h>
struct Module : juce::Component {
    Module(Plugin&, int index); void resized() override; void paint(juce::Graphics&) override; void pick(int);
    Plugin& p; int m; juce::ToggleButton on { "ON" }; juce::ComboBox artist;
    juce::OwnedArray<juce::Slider> knobs; juce::OwnedArray<juce::Label> names;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
};
struct Screen : juce::Component {
    Screen(Plugin&); void paint(juce::Graphics&) override; void resized() override; void file(bool save);
    Plugin& p; juce::Image header; juce::OwnedArray<Module> mods;
    juce::TextButton adv { "MODO AVANZADO" }, mix { "MIX ARTISTAS" }, save { "GUARDAR PRESET" }, load { "CARGAR PRESET" };
    std::unique_ptr<juce::GenericAudioProcessorEditor> advanced; std::unique_ptr<juce::FileChooser> chooser;
};
struct Editor : juce::AudioProcessorEditor {
    Editor(Plugin& p) : AudioProcessorEditor(p), screen(p) { addAndMakeVisible(screen); setResizable(true, true); setResizeLimits(768, 512, 1536, 1024); getConstrainer()->setFixedAspectRatio(1.5); setSize(1152, 768); }
    void resized() override { screen.setTransform(juce::AffineTransform::scale(getWidth() / 1536.0f)); screen.setBounds(0, 0, 1536, 1024); }
    Screen screen;
};
