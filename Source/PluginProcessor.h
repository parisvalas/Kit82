#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "DrumSynth.h"
#include <memory>
#include <atomic>

struct PadSample
{
    juce::AudioBuffer<float> data;
    double rate = 48000.0;
    juce::String path; // empty = built-in
};

class Kit82Processor : public juce::AudioProcessor
{
public:
    static constexpr int numPads = 16;
    Kit82Processor();

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Kit82"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // message thread
    bool loadSample (int pad, const juce::File& file);
    void resetToBuiltIn (int pad);
    void applyKit (int kitIndex);
    bool hasUserSample (int pad) const;
    juce::String getSampleName (int pad) const;
    void triggerFromUI (int pad) { uiTrigger[(size_t) pad].store (true); }
    int getHitCount (int pad) const { return hitCount[(size_t) pad].load(); }

    static juce::String pid (int pad, const char* p) { return "p" + juce::String (pad) + "_" + p; }
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setSample (int pad, std::shared_ptr<PadSample> s);
    void noteOn (int pad, float velocity);

    struct Voice
    {
        const PadSample* src = nullptr;
        bool active = false, fading = false;
        double srcPos = 0, dacPhase = 1.0;
        float held = 0, env = 1, vel = 1, fade = 1;
    };

    std::array<std::shared_ptr<PadSample>, numPads> samples;          // user samples (null = built-in)
    std::array<std::vector<std::shared_ptr<const PadSample>>, numPads> bank; // immutable synthesized variants
    juce::SpinLock sampleLock;
    std::array<Voice, numPads> voices;
    std::array<int, 128> noteToPad;
    std::array<std::atomic<bool>, numPads> uiTrigger {};
    std::array<std::atomic<int>, numPads> hitCount {};

    struct PadParams { std::atomic<float>* level, *pan, *tune, *decay, *sound; };
    std::array<PadParams, numPads> pp;
    std::atomic<float>* master, *dacRate, *bits8, *cutoff, *velSens;

    std::array<kit82::Biquad, 2> dacFilter;
    float lastCutoff = -1.0f;
    double hostRate = 44100.0;
    juce::AudioFormatManager formats;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Kit82Processor)
};
