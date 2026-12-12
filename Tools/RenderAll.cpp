// Renders every built-in Kit82 sound to WAV (raw synth, plus the 8-bit/28 kHz "character" version).
// Usage: Kit82Render <outputDir>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/DrumSynth.h"

static juce::AudioBuffer<float> character (const juce::AudioBuffer<float>& in, double sr, double dac = 28000.0)
{
    juce::AudioBuffer<float> out (1, in.getNumSamples());
    const float* s = in.getReadPointer (0);
    float* d = out.getWritePointer (0);
    double phase = 1.0, pos = 0; float held = 0;
    for (int i = 0; i < in.getNumSamples(); ++i)
    {
        phase += dac / sr;
        while (phase >= 1.0) { phase -= 1.0; const int k = juce::jmin ((int) pos, in.getNumSamples() - 1); held = kit82::mulaw8 (s[k]); pos += sr / dac; }
        d[i] = held;
    }
    kit82::Biquad lp; lp.set (kit82::Biquad::LP, sr, 12000, 0.707);
    for (int i = 0; i < out.getNumSamples(); ++i) d[i] = lp.process (d[i]);
    return out;
}

static bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    if (os == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, 1, 24, {}, 0));
    if (w == nullptr) return false;
    os.release();
    return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int main (int argc, char** argv)
{
    const juce::File dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                    : juce::File::getCurrentWorkingDirectory().getChildFile ("Kit82 Samples");
    const double sr = 48000.0;
    int count = 0, bad = 0;
    for (const auto& pad : kit82::kPads)
    {
        const auto& names = kit82::variantNames (pad.cat);
        for (int v = 0; v < names.size(); ++v)
        {
            auto buf = kit82::renderSound (pad.cat, v, pad.pitch, sr);
            const float pk = buf.getMagnitude (0, buf.getNumSamples());
            const float rms = buf.getRMSLevel (0, 0, buf.getNumSamples());
            if (! std::isfinite (pk) || pk < 0.1f) ++bad;
            const auto name = juce::String (pad.name) + " - " + names[v];
            const auto safe = juce::File::createLegalFileName (name.replace ("'", ""));
            auto sub = dir.getChildFile (pad.name);
            sub.createDirectory();
            writeWav (sub.getChildFile (safe + ".wav"), buf, sr);
            writeWav (sub.getChildFile (safe + " (8bit).wav"), character (buf, sr), sr);
            std::printf ("%-28s len %.2fs  peak %.2f  rms %.3f\n", name.toRawUTF8(), buf.getNumSamples() / sr, pk, rms);
            ++count;
        }
    }
    std::printf ("%d sounds rendered, %d suspicious\n", count, bad);
    return bad == 0 ? 0 : 1;
}
