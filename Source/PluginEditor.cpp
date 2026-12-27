#include "PluginEditor.h"

namespace
{
const juce::Colour bg (0xff1c1a18), panel (0xff2a2724), accent (0xffff8a2a), text (0xffe8dccb);
const juce::Colour rowCols[4] = { juce::Colour (0xffc8553d), juce::Colour (0xffd9a441),
                                  juce::Colour (0xff6c9a8b), juce::Colour (0xff8e7cc3) };

// Call after creating the attachment, which installs its own text function.
void showDecimals (juce::Slider& s, int places)
{
    s.textFromValueFunction = [places] (double v) { return places > 0 ? juce::String (v, places) : juce::String (juce::roundToInt (v)); };
    s.updateText();
}
}

void Kit82Editor::Pad::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    const auto base = rowCols[index / 4];
    g.setColour (base.darker (0.6f).interpolatedWith (base.brighter (0.4f), flash));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (selected ? accent : base.darker (0.2f));
    g.drawRoundedRectangle (r, 6.0f, selected ? 2.5f : 1.0f);
    g.setColour (text);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (kit82::kPads[(size_t) index].name, r.reduced (6).toNearestInt().removeFromTop ((int) r.getHeight() / 2 + 6),
                      juce::Justification::centred, 1);
    g.setFont (juce::FontOptions (10.5f));
    g.setColour (text.withAlpha (0.6f));
    g.drawFittedText (sampleName, r.reduced (6).toNearestInt().removeFromBottom ((int) r.getHeight() / 2 - 6),
                      juce::Justification::centred, 1);
}

Kit82Editor::Kit82Editor (Kit82Processor& p) : AudioProcessorEditor (p), proc (p)
{
    lnf.setColour (juce::Slider::rotarySliderFillColourId, accent);
    lnf.setColour (juce::Slider::rotarySliderOutlineColourId, panel.brighter (0.2f));
    lnf.setColour (juce::Slider::thumbColourId, text);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::Slider::textBoxTextColourId, text);
    lnf.setColour (juce::Label::textColourId, text);
    lnf.setColour (juce::TextButton::buttonColourId, panel.brighter (0.15f));
    lnf.setColour (juce::ToggleButton::textColourId, text);
    lnf.setColour (juce::ToggleButton::tickColourId, accent);
    setLookAndFeel (&lnf);

    for (int i = 0; i < Kit82Processor::numPads; ++i)
    {
        auto& pd = pads[(size_t) i];
        pd.index = i;
        pd.sampleName = proc.getSampleName (i);
        pd.onHit = [this] (int idx) { selectPad (idx); proc.triggerFromUI (idx); };
        addAndMakeVisible (pd);
        lastHits[(size_t) i] = proc.getHitCount (i);
    }

    for (auto* k : { &level, &pan, &tune, &decay }) addAndMakeVisible (k->slider), addAndMakeVisible (k->label);
    setupKnob (level, "Level"); setupKnob (pan, "Pan"); setupKnob (tune, "Tune"); setupKnob (decay, "Decay");
    setupKnob (master, "Master"); setupKnob (dacRate, "DAC Rate"); setupKnob (cutoff, "Filter"); setupKnob (velSens, "Vel Sens");
    for (auto* k : { &master, &dacRate, &cutoff, &velSens }) addAndMakeVisible (k->slider), addAndMakeVisible (k->label);

    auto& s = proc.apvts;
    aMaster = std::make_unique<SA> (s, "master", master.slider);
    aDac    = std::make_unique<SA> (s, "dacRate", dacRate.slider);
    aCutoff = std::make_unique<SA> (s, "cutoff", cutoff.slider);
    aVel    = std::make_unique<SA> (s, "velSens", velSens.slider);
    for (auto* k : { &master, &velSens }) showDecimals (k->slider, 2);
    for (auto* k : { &dacRate, &cutoff }) showDecimals (k->slider, 0);
    aBits   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, "bits8", bits8);
    addAndMakeVisible (bits8);

    padName.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    padName.setColour (juce::Label::textColourId, accent);
    sampleLabel.setColour (juce::Label::textColourId, text.withAlpha (0.7f));
    addAndMakeVisible (padName); addAndMakeVisible (sampleLabel);
    addAndMakeVisible (loadBtn); addAndMakeVisible (resetBtn);
    addAndMakeVisible (soundBox); addAndMakeVisible (kitBox);
    lnf.setColour (juce::ComboBox::backgroundColourId, panel.brighter (0.15f));
    lnf.setColour (juce::ComboBox::textColourId, text);
    lnf.setColour (juce::ComboBox::outlineColourId, accent.withAlpha (0.5f));
    lnf.setColour (juce::ComboBox::arrowColourId, accent);
    lnf.setColour (juce::PopupMenu::backgroundColourId, panel);
    lnf.setColour (juce::PopupMenu::textColourId, text);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.4f));
    kitBox.setTextWhenNothingSelected ("Load kit...");
    int id = 1;
    for (const auto& k : kit82::kitPresets()) kitBox.addItem (k.name, id++);
    kitBox.onChange = [this] { if (kitBox.getSelectedItemIndex() >= 0) { proc.applyKit (kitBox.getSelectedItemIndex()); selectPad (selected); } };
    soundBox.onChange = [this] { if (! rebuildingSoundBox && proc.hasUserSample (selected)) { proc.resetToBuiltIn (selected); selectPad (selected); } };

    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  if (fc.getResult().existsAsFile() && proc.loadSample (selected, fc.getResult()))
                                      selectPad (selected);
                              });
    };
    resetBtn.onClick = [this] { proc.resetToBuiltIn (selected); selectPad (selected); };

    selectPad (0);
    setSize (820, 480);
    startTimerHz (30);
}

Kit82Editor::~Kit82Editor() { setLookAndFeel (nullptr); }

void Kit82Editor::setupKnob (Knob& k, const juce::String& name)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
}

void Kit82Editor::selectPad (int pad)
{
    selected = pad;
    for (auto& pd : pads) { pd.selected = pd.index == pad; pd.sampleName = proc.getSampleName (pd.index); pd.repaint(); }
    padName.setText (kit82::kPads[(size_t) pad].name + juce::String ("  (note ") + juce::String (kit82::kPads[(size_t) pad].note) + ")",
                     juce::dontSendNotification);
    sampleLabel.setText (proc.hasUserSample (pad) ? "User sample: " + proc.getSampleName (pad) : juce::String ("Built-in sound"),
                         juce::dontSendNotification);
    auto& s = proc.apvts;
    const juce::ScopedValueSetter<bool> svs (rebuildingSoundBox, true);
    aLevel.reset(); aPan.reset(); aTune.reset(); aDecay.reset(); aSound.reset();
    soundBox.clear (juce::dontSendNotification);
    soundBox.addItemList (kit82::variantNames (kit82::kPads[(size_t) pad].cat), 1);
    aSound = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, Kit82Processor::pid (pad, "sound"), soundBox);
    aLevel = std::make_unique<SA> (s, Kit82Processor::pid (pad, "level"), level.slider);
    aPan   = std::make_unique<SA> (s, Kit82Processor::pid (pad, "pan"), pan.slider);
    aTune  = std::make_unique<SA> (s, Kit82Processor::pid (pad, "tune"), tune.slider);
    aDecay = std::make_unique<SA> (s, Kit82Processor::pid (pad, "decay"), decay.slider);
    for (auto* k : { &level, &pan, &tune, &decay }) showDecimals (k->slider, 2);
}

void Kit82Editor::filesDropped (const juce::StringArray& files, int x, int y)
{
    for (auto& pd : pads)
        if (pd.getBounds().contains (x, y))
        {
            if (proc.loadSample (pd.index, juce::File (files[0]))) selectPad (pd.index);
            return;
        }
}

void Kit82Editor::timerCallback()
{
    for (auto& pd : pads)
    {
        const int h = proc.getHitCount (pd.index);
        if (h != lastHits[(size_t) pd.index]) { lastHits[(size_t) pd.index] = h; pd.flash = 1.0f; }
        if (pd.flash > 0.0f) { pd.flash = juce::jmax (0.0f, pd.flash - 0.12f); pd.repaint(); }
        if (const auto nm = proc.getSampleName (pd.index); nm != pd.sampleName) { pd.sampleName = nm; pd.repaint(); }
    }
}

void Kit82Editor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (panel);
    g.fillRoundedRectangle (460, 50, 350, 270, 8);
    g.fillRoundedRectangle (10, 370, 800, 100, 8);
    g.setColour (accent);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("KIT82", 14, 8, 200, 34, juce::Justification::centredLeft);
    g.setColour (text.withAlpha (0.5f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("80s drum computer  -  drop WAV/AIFF on any pad", 120, 8, 480, 34, juce::Justification::centredLeft);
    g.drawText ("CHARACTER", 20, 374, 200, 16, juce::Justification::centredLeft);
}

void Kit82Editor::resized()
{
    const int padSize = 106;
    for (auto& pd : pads)
        pd.setBounds (10 + (pd.index % 4) * (padSize + 4), 50 + (pd.index / 4) * (padSize - 28 + 2), padSize, padSize - 28);

    padName.setBounds (472, 58, 330, 26);
    soundBox.setBounds (472, 88, 200, 24);
    sampleLabel.setBounds (472, 238, 330, 20);
    kitBox.setBounds (610, 12, 200, 26);
    int x = 470;
    for (auto* k : { &level, &pan, &tune, &decay })
    {
        k->label.setBounds (x, 120, 82, 16);
        k->slider.setBounds (x, 136, 82, 98);
        x += 84;
    }
    loadBtn.setBounds (474, 270, 160, 30);
    resetBtn.setBounds (644, 270, 150, 30);

    x = 120;
    for (auto* k : { &master, &dacRate, &cutoff, &velSens })
    {
        k->label.setBounds (x, 374, 100, 16);
        k->slider.setBounds (x, 390, 100, 76);
        x += 130;
    }
    bits8.setBounds (30, 410, 80, 30);
}
