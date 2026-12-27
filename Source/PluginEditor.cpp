#include "PluginEditor.h"
struct Def { const char* title; const char* on; std::vector<const char*> ids; juce::uint32 colour; std::vector<std::pair<const char*, std::vector<float>>> profiles; };
static const std::vector<Def> defs {
  { "ECUALIZACION", "eqOn", {"low","mid","high","air"}, 0xffff2bd6, { {"Bad Bunny", {0,2.5f,3,2}}, {"Daddy Yankee", {-1,1,4,2}}, {"Feid", {-2,-1,2,4}}, {"El Alfa", {1,3,3,1}} } },
  { "COMPRESOR", "compOn", {"thr","ratio","att","rel"}, 0xff22cfff, { {"El Alfa", {-14,3,5,100}}, {"Don Omar", {-18,4,10,150}}, {"Bad Bunny", {-16,3,12,120}}, {"Feid", {-15,2.5f,15,120}} } },
  { "REVERB", "revOn", {"decay","pre","rmix"}, 0xff4d6bff, { {"Feid", {1.8f,20,0.35f}}, {"Bad Bunny", {2.4f,35,0.3f}}, {"Daddy Yankee", {1.2f,10,0.2f}}, {"Rochy RD", {0.9f,5,0.18f}} } },
  { "DELAY", "dlyOn", {"beats","fb","dmix"}, 0xffb14dff, { {"Rochy RD", {1,0.4f,0.3f}}, {"Bad Bunny", {0.75f,0.35f,0.25f}}, {"El Alfa", {0.5f,0.25f,0.2f}}, {"Feid", {1,0.3f,0.2f}} } },
  { "LIMITADOR", "limOn", {"lthr","lrel","ceil"}, 0xffd04dff, {} } };
Module::Module(Plugin& pl, int i) : p(pl), m(i) {
    auto& d = defs[(size_t) i]; addAndMakeVisible(on); ba = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, d.on, on);
    if (! d.profiles.empty()) { addAndMakeVisible(artist); int n = 1; for (auto& pr : d.profiles) artist.addItem(juce::String("Estilo ") + pr.first, n++);
        artist.setTextWhenNothingSelected("Selecciona artista"); artist.setSelectedId(p.state.state.getProperty(juce::String("art") + juce::String(m), 0), juce::dontSendNotification);
        artist.onChange = [this] { pick(artist.getSelectedId()); }; }
    for (auto* id : d.ids) {
        auto* k = knobs.add(new juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow)); addAndMakeVisible(k);
        k->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(d.colour)); sa.add(new juce::AudioProcessorValueTreeState::SliderAttachment(p.state, id, *k)); k->setNumDecimalPlacesToDisplay(2);
        auto* l = names.add(new juce::Label({}, p.state.getParameter(id)->getName(20))); l->setJustificationType(juce::Justification::centred); l->setMinimumHorizontalScale(0.7f); addAndMakeVisible(l);
    }
}
void Module::pick(int id) {
    auto& d = defs[(size_t) m]; if (id < 1) return; p.state.state.setProperty(juce::String("art") + juce::String(m), id, nullptr);
    for (size_t k = 0; k < d.ids.size(); ++k) { auto* par = p.state.getParameter(d.ids[k]); par->beginChangeGesture(); par->setValueNotifyingHost(par->convertTo0to1(d.profiles[(size_t) id - 1].second[k])); par->endChangeGesture(); }
}
void Module::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(3); auto c = juce::Colour(defs[(size_t) m].colour);
    g.setColour(juce::Colour(0xee0d0620)); g.fillRoundedRectangle(r, 14); g.setColour(c.withAlpha(0.3f)); g.drawRoundedRectangle(r, 14, 6); g.setColour(c); g.drawRoundedRectangle(r, 14, 2);
    g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(24, juce::Font::bold)); g.drawText(defs[(size_t) m].title, 20, 12, getWidth() - 110, 30, juce::Justification::left);
}
void Module::resized() {
    on.setBounds(getWidth() - 80, 12, 70, 30); artist.setBounds(30, 65, getWidth() - 60, 38);
    int w = (getWidth() - 20) / knobs.size(); int y = artist.isVisible() ? getHeight() - 165 : 55;
    for (int i = 0; i < knobs.size(); ++i) { knobs[i]->setBounds(10 + i * w, y, w, artist.isVisible() ? 125 : 130); names[i]->setBounds(10 + i * w, knobs[i]->getBottom(), w, 24); }
}
Screen::Screen(Plugin& pl) : p(pl), header(juce::ImageCache::getFromMemory(BinaryData::header_png, BinaryData::header_pngSize)) {
    for (int i = 0; i < 5; ++i) addAndMakeVisible(mods.add(new Module(p, i)));
    for (auto* b : { &adv, &mix, &save, &load }) { addAndMakeVisible(b); b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1b0a3a)); }
    adv.onClick = [this] { if (advanced) { advanced.reset(); return; } advanced = std::make_unique<juce::GenericAudioProcessorEditor>(p); addAndMakeVisible(*advanced); advanced->setBounds(368, 345, 800, 660); };
    mix.onClick = [this] { for (int i = 0; i < 4; ++i) mods[i]->artist.setSelectedId(1 + juce::Random::getSystemRandom().nextInt(4)); };
    save.onClick = [this] { file(true); }; load.onClick = [this] { file(false); };
}
void Screen::file(bool s) {
    chooser = std::make_unique<juce::FileChooser>("Preset", juce::File(), "*.rsk");
    chooser->launchAsync(s ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, s](const juce::FileChooser& fc) {
        auto f = fc.getResult(); if (f == juce::File()) return; juce::MemoryBlock d;
        if (s) { p.getStateInformation(d); f.withFileExtension("rsk").replaceWithData(d.getData(), d.getSize()); }
        else if (f.loadFileAsData(d)) { p.setStateInformation(d.getData(), (int) d.getSize()); for (int i = 0; i < 4; ++i) mods[i]->artist.setSelectedId(p.state.state.getProperty(juce::String("art") + juce::String(i), 0), juce::dontSendNotification); } });
}
void Screen::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff07020f)); g.drawImageAt(header, 0, 0); }
void Screen::resized() {
    adv.setBounds(43, 281, 245, 48); mix.setBounds(459, 281, 325, 48); save.setBounds(892, 281, 206, 48); load.setBounds(1111, 281, 204, 48);
    const int x[] { 12, 424, 793, 1151 }, w[] { 406, 363, 350, 373 };
    for (int i = 0; i < 4; ++i) mods[i]->setBounds(x[i], 345, w[i], 416);
    mods[4]->setBounds(84, 770, 500, 220);
}
juce::AudioProcessorEditor* Plugin::createEditor() { return new Editor(*this); }
