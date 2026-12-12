#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class Kit82Editor : public juce::AudioProcessorEditor,
                    public juce::FileDragAndDropTarget,
                    private juce::Timer
{
public:
    explicit Kit82Editor (Kit82Processor&);
    ~Kit82Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    struct Pad : juce::Component
    {
        int index = 0; bool selected = false; float flash = 0; juce::String sampleName;
        std::function<void (int)> onHit;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override { if (onHit) onHit (index); }
    };
    struct Knob { juce::Slider slider; juce::Label label; };

    void timerCallback() override;
    void selectPad (int pad);
    void setupKnob (Knob&, const juce::String& name);

    Kit82Processor& proc;
    juce::LookAndFeel_V4 lnf;
    std::array<Pad, Kit82Processor::numPads> pads;
    std::array<int, Kit82Processor::numPads> lastHits {};
    int selected = 0;
    bool rebuildingSoundBox = false;

    Knob level, pan, tune, decay, master, dacRate, cutoff, velSens;
    juce::ToggleButton bits8 { "8-bit" };
    juce::TextButton loadBtn { "Load sample..." }, resetBtn { "Built-in" };
    juce::Label padName, sampleLabel;
    juce::ComboBox soundBox, kitBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aSound;
    std::unique_ptr<juce::FileChooser> chooser;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SA> aLevel, aPan, aTune, aDecay, aMaster, aDac, aCutoff, aVel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aBits;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Kit82Editor)
};
