#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace kit82;

Kit82Processor::Kit82Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Kit82", createLayout())
{
    formats.registerBasicFormats();
    noteToPad.fill (-1);
    for (int i = 0; i < numPads; ++i)
    {
        noteToPad[(size_t) kPads[(size_t) i].note] = i;
        pp[(size_t) i] = { apvts.getRawParameterValue (pid (i, "level")), apvts.getRawParameterValue (pid (i, "pan")),
                           apvts.getRawParameterValue (pid (i, "tune")),  apvts.getRawParameterValue (pid (i, "decay")),
                           apvts.getRawParameterValue (pid (i, "sound")) };
        const auto& info = kPads[(size_t) i];
        for (int v = 0; v < variantNames (info.cat).size(); ++v)
        {
            auto s = std::make_shared<PadSample>();
            s->data = renderSound (info.cat, v, info.pitch, 48000.0);
            s->rate = 48000.0;
            bank[(size_t) i].push_back (std::move (s));
        }
    }
    noteToPad[35] = 0;  // acoustic kick
    noteToPad[40] = 1;  // electric snare
    noteToPad[44] = 4;  // pedal hat
    noteToPad[57] = 6;  // crash 2
    noteToPad[59] = 7;  // ride 2
    master  = apvts.getRawParameterValue ("master");
    dacRate = apvts.getRawParameterValue ("dacRate");
    bits8   = apvts.getRawParameterValue ("bits8");
    cutoff  = apvts.getRawParameterValue ("cutoff");
    velSens = apvts.getRawParameterValue ("velSens");
}

juce::AudioProcessorValueTreeState::ParameterLayout Kit82Processor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < numPads; ++i)
    {
        const String n = kPads[(size_t) i].name;
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid (i, "sound"), 1 }, n + " Sound", variantNames (kPads[(size_t) i].cat), 0));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "level"), 1 }, n + " Level", NormalisableRange<float> (0.0f, 1.0f), 0.8f));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "pan"), 1 },   n + " Pan",   NormalisableRange<float> (-1.0f, 1.0f), 0.0f));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "tune"), 1 },  n + " Tune",  NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
                                                      AudioParameterFloatAttributes().withLabel ("st")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "decay"), 1 }, n + " Decay", NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "master", 1 }, "Master", NormalisableRange<float> (0.0f, 1.5f), 0.8f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "dacRate", 1 }, "DAC Rate",
                                                  NormalisableRange<float> (8000.0f, 48000.0f, 1.0f, 0.6f), 28000.0f,
                                                  AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bits8", 1 }, "8-bit Companding", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Output Filter",
                                                  NormalisableRange<float> (1000.0f, 20000.0f, 1.0f, 0.4f), 12000.0f,
                                                  AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "velSens", 1 }, "Velocity Sens", NormalisableRange<float> (0.0f, 1.0f), 0.3f));
    return l;
}

void Kit82Processor::prepareToPlay (double sr, int)
{
    hostRate = sr;
    for (auto& v : voices) v = {};
    for (auto& f : dacFilter) f.reset();
    lastCutoff = -1.0f;
}

void Kit82Processor::noteOn (int pad, float velocity)
{
    const int group = kPads[(size_t) pad].chokeGroup;
    if (group != 0)
        for (int i = 0; i < numPads; ++i)
            if (i != pad && kPads[(size_t) i].chokeGroup == group && voices[(size_t) i].active)
                voices[(size_t) i].fading = true;

    auto& v = voices[(size_t) pad];
    v = {};
    if (samples[(size_t) pad] != nullptr)
        v.src = samples[(size_t) pad].get();
    else
    {
        const auto& b = bank[(size_t) pad];
        v.src = b[(size_t) juce::jlimit (0, (int) b.size() - 1, (int) pp[(size_t) pad].sound->load())].get();
    }
    v.active = true;
    const float s = velSens->load();
    v.vel = 1.0f - s + s * velocity;
    hitCount[(size_t) pad].fetch_add (1);
}

void Kit82Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();

    const juce::SpinLock::ScopedTryLockType lock (sampleLock);
    if (! lock.isLocked()) return;

    for (int i = 0; i < numPads; ++i)
        if (uiTrigger[(size_t) i].exchange (false)) noteOn (i, 0.8f);

    if (const float c = cutoff->load(); c != lastCutoff)
    {
        for (auto& f : dacFilter) f.set (Biquad::LP, hostRate, c, 0.707);
        lastCutoff = c;
    }

    const double dac = dacRate->load();
    const double dacInc = dac / hostRate;
    const bool crush = bits8->load() > 0.5f;
    const float fadeStep = (float) (1.0 / (0.003 * hostRate));
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    auto renderRange = [&] (int start, int end)
    {
        for (int p = 0; p < numPads; ++p)
        {
            auto& v = voices[(size_t) p];
            if (! v.active) continue;
            const auto* smp = v.src;
            if (smp == nullptr || smp->data.getNumSamples() < 2) { v.active = false; continue; }

            const auto& prm = pp[(size_t) p];
            const float lvl = prm.level->load() * v.vel;
            const float pan = prm.pan->load();
            const float gl = std::cos ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f) * lvl;
            const float gr = std::sin ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f) * lvl;
            const double step = (smp->rate / dac) * std::pow (2.0, prm.tune->load() / 12.0);
            const float dec = prm.decay->load();
            const float decCoeff = dec >= 0.999f ? 1.0f
                                 : (float) std::exp (-1.0 / ((0.02 + dec * dec * 2.0) * hostRate));
            const float* src = smp->data.getReadPointer (0);
            const int len = smp->data.getNumSamples();

            for (int i = start; i < end && v.active; ++i)
            {
                v.dacPhase += dacInc;
                while (v.dacPhase >= 1.0)
                {
                    v.dacPhase -= 1.0;
                    const int idx = (int) v.srcPos;
                    if (idx >= len - 1) { v.active = false; break; }
                    const float fr = (float) (v.srcPos - idx);
                    const float s = src[idx] + fr * (src[idx + 1] - src[idx]);
                    v.held = crush ? mulaw8 (s) : s;
                    v.srcPos += step;
                }
                if (! v.active) break;
                float out = v.held * v.env;
                v.env *= decCoeff;
                if (v.fading)
                {
                    v.fade -= fadeStep;
                    if (v.fade <= 0.0f) { v.active = false; break; }
                    out *= v.fade;
                }
                L[i] += out * gl;
                R[i] += out * gr;
            }
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int t = juce::jlimit (0, numSamples, meta.samplePosition);
        renderRange (pos, t);
        pos = t;
        if (msg.isNoteOn())
            if (const int pad = noteToPad[(size_t) msg.getNoteNumber()]; pad >= 0)
                noteOn (pad, msg.getFloatVelocity());
    }
    renderRange (pos, numSamples);

    const float m = master->load();
    for (int i = 0; i < numSamples; ++i)
    {
        L[i] = dacFilter[0].process (L[i]) * m;
        R[i] = dacFilter[1].process (R[i]) * m;
    }
}

void Kit82Processor::setSample (int pad, std::shared_ptr<PadSample> s)
{
    {
        const juce::SpinLock::ScopedLockType lock (sampleLock);
        std::swap (samples[(size_t) pad], s);
        voices[(size_t) pad].active = false; // voice may point at the old sample
    }
    // old sample is freed here, off the audio thread
}

void Kit82Processor::resetToBuiltIn (int pad) { setSample (pad, nullptr); }

bool Kit82Processor::hasUserSample (int pad) const
{
    const juce::SpinLock::ScopedLockType lock (sampleLock);
    return samples[(size_t) pad] != nullptr;
}

void Kit82Processor::applyKit (int kitIndex)
{
    const auto& kits = kitPresets();
    if (! juce::isPositiveAndBelow (kitIndex, (int) kits.size())) return;
    for (int i = 0; i < numPads; ++i)
    {
        const int v = juce::jmax (0, variantNames (kPads[(size_t) i].cat).indexOf (kits[(size_t) kitIndex].sounds[(size_t) i]));
        if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (pid (i, "sound"))))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v));
            prm->endChangeGesture();
        }
        resetToBuiltIn (i);
    }
}

bool Kit82Processor::loadSample (int pad, const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (file));
    if (r == nullptr || r->lengthInSamples <= 1) return false;
    const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 20.0));
    juce::AudioBuffer<float> tmp ((int) r->numChannels, n);
    r->read (&tmp, 0, n, 0, true, true);

    auto s = std::make_shared<PadSample>();
    s->data.setSize (1, n);
    s->data.clear();
    for (int c = 0; c < tmp.getNumChannels(); ++c)
        s->data.addFrom (0, 0, tmp, c, 0, n, 1.0f / (float) tmp.getNumChannels());
    s->rate = r->sampleRate;
    s->path = file.getFullPathName();
    setSample (pad, std::move (s));
    return true;
}

juce::String Kit82Processor::getSampleName (int pad) const
{
    const juce::SpinLock::ScopedLockType lock (sampleLock);
    const auto& s = samples[(size_t) pad];
    if (s != nullptr) return juce::File (s->path).getFileName();
    return variantNames (kPads[(size_t) pad].cat)[(int) pp[(size_t) pad].sound->load()];
}

void Kit82Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::ValueTree sm ("Samples");
    {
        const juce::SpinLock::ScopedLockType lock (sampleLock);
        for (int i = 0; i < numPads; ++i)
            if (samples[(size_t) i] && samples[(size_t) i]->path.isNotEmpty())
                sm.appendChild (juce::ValueTree ("S", { { "pad", i }, { "path", samples[(size_t) i]->path } }), nullptr);
    }
    state.appendChild (sm, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void Kit82Processor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType())) return;
    auto sm = state.getChildWithName ("Samples");
    state.removeChild (sm, nullptr);
    apvts.replaceState (state);

    for (int i = 0; i < numPads; ++i) resetToBuiltIn (i);
    for (auto c : sm)
    {
        const int pad = c["pad"];
        const juce::File f (c["path"].toString());
        if (juce::isPositiveAndBelow (pad, numPads) && f.existsAsFile()) loadSample (pad, f);
    }
}

juce::AudioProcessorEditor* Kit82Processor::createEditor() { return new Kit82Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Kit82Processor(); }
