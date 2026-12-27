#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

// Kit82 sound engine: every built-in sound is synthesized (no third-party samples).
// The 8-bit companding + DAC-rate character is applied at playback, not here.
namespace kit82
{
enum Cat { Kick, Snare, Rim, Clap, HatC, HatO, Crash, Ride, Tom, Cowbell, Conga, Shaker, Tamb, NumCats };

struct PadInfo { const char* name; int note; int chokeGroup; Cat cat; double pitch; };

inline const std::array<PadInfo, 16> kPads {{
    { "Kick", 36, 0, Kick, 1.0 },        { "Snare", 38, 0, Snare, 1.0 },    { "Rim", 37, 0, Rim, 1.0 },        { "Clap", 39, 0, Clap, 1.0 },
    { "Hat Closed", 42, 1, HatC, 1.0 },  { "Hat Open", 46, 1, HatO, 1.0 },  { "Crash", 49, 0, Crash, 1.0 },    { "Ride", 51, 0, Ride, 1.0 },
    { "Tom Lo", 41, 0, Tom, 0.68 },      { "Tom Mid", 45, 0, Tom, 1.0 },    { "Tom Hi", 48, 0, Tom, 1.42 },    { "Cowbell", 56, 0, Cowbell, 1.0 },
    { "Conga Lo", 64, 0, Conga, 0.72 },  { "Conga Hi", 62, 0, Conga, 1.0 }, { "Shaker", 69, 0, Shaker, 1.0 },  { "Tamb", 54, 0, Tamb, 1.0 } }};

inline const juce::StringArray& variantNames (Cat c)
{
    static const std::array<juce::StringArray, NumCats> names {{
        { "Classic", "Boom Long", "Boom Short", "Club", "Street", "Hex", "Gated Room", "Synth Pop", "Tight Funk", "Arena" },
        { "Classic", "Classic High", "Boom", "Club", "Street", "Hex", "Gated '85", "Power Ballad", "Piccolo", "Fat Low", "Electro", "Crack" },
        { "Classic", "Boom", "Club", "Sidestick" },
        { "Classic", "Boom", "Club", "Gated Clap", "Big Stack", "Snap" },
        { "Classic", "Boom", "Club", "Street", "Tick", "Pop Tight", "Shaker Hat" },
        { "Classic", "Boom", "Club", "Street", "Tick", "Pop", "Sizzle" },
        { "Classic", "Boom Cymbal", "Club Crash", "Splash", "China Trash" },
        { "Classic", "Club Ride", "Bell" },
        { "Classic", "Boom", "Club", "Hex", "Gated", "Zap", "Tuned" },
        { "Boom", "Classic", "Agogo" },
        { "Classic", "Boom", "Timbale", "Slap" },
        { "Cabasa", "Shaker", "Maracas" },
        { "Tamb", "Long Tamb", "Jingle" } }};
    return names[(size_t) c];
}

struct KitPreset { const char* name; std::array<const char*, 16> sounds; };

// order: Kick Snare Rim Clap | HatC HatO Crash Ride | TomLo TomMid TomHi Cowbell | CongaLo CongaHi Shaker Tamb
inline const std::array<KitPreset, 9>& kitPresets()
{
    static const std::array<KitPreset, 9> kits {{
        { "Classic",         {{ "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Cabasa", "Tamb" }} },
        { "Boom",          {{ "Boom Long", "Boom", "Boom", "Boom", "Boom", "Boom", "Boom Cymbal", "Bell", "Boom", "Boom", "Boom", "Boom", "Boom", "Boom", "Maracas", "Tamb" }} },
        { "Club",          {{ "Club", "Club", "Club", "Club", "Club", "Club", "Club Crash", "Club Ride", "Club", "Club", "Club", "Boom", "Classic", "Classic", "Shaker", "Tamb" }} },
        { "Street",          {{ "Street", "Street", "Sidestick", "Classic", "Street", "Street", "Classic", "Classic", "Tuned", "Tuned", "Tuned", "Classic", "Classic", "Classic", "Cabasa", "Tamb" }} },
        { "Hex",      {{ "Hex", "Hex", "Club", "Snap", "Tick", "Tick", "Splash", "Club Ride", "Hex", "Hex", "Hex", "Agogo", "Slap", "Slap", "Maracas", "Jingle" }} },
        { "Gated '85",    {{ "Gated Room", "Gated '85", "Sidestick", "Gated Clap", "Classic", "Classic", "Club Crash", "Classic", "Gated", "Gated", "Gated", "Classic", "Timbale", "Timbale", "Shaker", "Long Tamb" }} },
        { "Synth Pop",    {{ "Synth Pop", "Electro", "Boom", "Big Stack", "Pop Tight", "Pop", "Splash", "Bell", "Zap", "Zap", "Zap", "Boom", "Boom", "Boom", "Shaker", "Jingle" }} },
        { "Power Ballad", {{ "Arena", "Power Ballad", "Sidestick", "Big Stack", "Street", "Sizzle", "China Trash", "Bell", "Gated", "Gated", "Gated", "Classic", "Timbale", "Timbale", "Cabasa", "Long Tamb" }} },
        { "Funk Machine", {{ "Tight Funk", "Crack", "Classic", "Club", "Tick", "Club", "Classic", "Club Ride", "Tuned", "Tuned", "Tuned", "Boom", "Slap", "Slap", "Maracas", "Tamb" }} } }};
    return kits;
}

struct Biquad
{
    enum Type { LP, HP, BP };
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (Type t, double sr, double f, double q)
    {
        f = juce::jlimit (10.0, sr * 0.45, f);
        const double w = juce::MathConstants<double>::twoPi * f / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double a0 = 1.0 + al;
        switch (t)
        {
            case LP: b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; break;
            case HP: b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; break;
            case BP: b0 = al; b1 = 0; b2 = -al; break;
        }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    float process (float x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
    void reset() { z1 = z2 = 0; }
};

namespace detail
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;

struct Ctx
{
    double sr; std::vector<float> d; juce::Random rng;
    Ctx (double s, double len, int seed) : sr (s), d ((size_t) (len * s), 0.0f), rng (seed) {}
    int n() const { return (int) d.size(); }
    double t (int i) const { return i / sr; }
    float noise() { return rng.nextFloat() * 2.0f - 1.0f; }
};

inline double sq (double f, double t) { return std::fmod (f * t, 1.0) < 0.5 ? 1.0 : -1.0; }
inline double metal (double t, double k)
{
    static const double fs[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 }; // classic 6-square cymbal bank
    double s = 0; for (double f : fs) s += sq (f * k, t); return s / 6.0;
}
inline double sat (double x, double drive) { return drive <= 1.0 ? x : std::tanh (x * drive) / std::tanh (drive); }

// verb: 0 none, 1 gated (gate = seconds), 2 big hall
inline void addVerb (Ctx& c, int type, double gate = 0.3)
{
    if (type == 0) return;
    juce::Reverb rv;
    rv.setSampleRate (c.sr);
    juce::Reverb::Parameters p;
    p.roomSize = type == 1 ? 0.84f : 0.93f;
    p.damping  = type == 1 ? 0.3f : 0.55f;
    p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = 0.0f;
    rv.setParameters (p);
    rv.reset();
    std::vector<float> wet (c.d);
    rv.processMono (wet.data(), c.n());
    const double mix = type == 1 ? 0.55 : 0.3;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        const double g = type == 1 ? (t < gate ? 1.0 : std::exp (-(t - gate) / 0.008)) : 1.0;
        c.d[(size_t) i] += (float) (wet[(size_t) i] * mix * g);
    }
}

inline void kick (Ctx& c, int v)
{
    struct P { double fEnd, sweep, sweepT, decay, click, drive, noise; int verb; };
    static const P ps[] = {
        { 50, 110, 0.03, 0.18, 0.4, 1.0, 0.0, 0 }, { 47, 40, 0.06, 0.8, 0.05, 1.0, 0.0, 0 }, { 52, 60, 0.04, 0.3, 0.1, 1.0, 0.0, 0 },
        { 55, 220, 0.012, 0.28, 0.8, 2.5, 0.0, 0 }, { 60, 150, 0.02, 0.14, 0.6, 1.3, 0.0, 0 }, { 58, 260, 0.07, 0.32, 0.3, 1.8, 0.08, 0 },
        { 55, 130, 0.025, 0.2, 0.5, 1.5, 0.0, 1 }, { 45, 320, 0.01, 0.25, 0.3, 3.0, 0.0, 0 }, { 72, 90, 0.012, 0.08, 1.0, 1.2, 0.0, 0 },
        { 50, 120, 0.03, 0.35, 0.5, 1.6, 0.0, 2 } };
    const auto& p = ps[v];
    Biquad lp; lp.set (Biquad::LP, c.sr, 3000, 0.7);
    double ph = 0;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        ph += (p.fEnd + p.sweep * std::exp (-t / p.sweepT)) / c.sr;
        double s = std::sin (twoPi * ph) * std::exp (-t / p.decay);
        s = sat (s, p.drive);
        s += lp.process (c.noise()) * p.click * std::exp (-t / 0.003) + c.noise() * p.noise * std::exp (-t / 0.05);
        c.d[(size_t) i] = (float) s;
    }
    addVerb (c, p.verb, 0.22);
}

inline void snare (Ctx& c, int v)
{
    struct P { double f1, f2, toneDec, sweep, nBP, nQ, nHP, nDec, toneMix, noiseMix; int verb; double gate; };
    static const P ps[] = {
        { 180, 330, 0.06, 0.0, 3000, 0.7, 800, 0.11, 0.5, 1.2, 0, 0 },  { 240, 440, 0.05, 0.0, 4000, 0.7, 1200, 0.09, 0.5, 1.2, 0, 0 },
        { 238, 476, 0.08, 0.0, 5000, 0.6, 1500, 0.06, 0.8, 0.8, 0, 0 },  { 190, 340, 0.05, 0.3, 4500, 0.5, 1000, 0.18, 0.6, 1.3, 0, 0 },
        { 200, 360, 0.04, 0.0, 2500, 0.8, 600, 0.12, 0.4, 1.4, 0, 0 },   { 220, 0, 0.12, 1.2, 1800, 0.8, 500, 0.15, 0.9, 0.7, 0, 0 },
        { 190, 330, 0.07, 0.0, 2800, 0.7, 700, 0.12, 0.5, 1.2, 1, 0.32 },{ 170, 300, 0.08, 0.0, 2500, 0.7, 600, 0.14, 0.5, 1.2, 2, 0 },
        { 320, 560, 0.04, 0.0, 6000, 0.8, 2000, 0.07, 0.5, 1.1, 0, 0 },  { 140, 250, 0.1, 0.0, 2000, 0.6, 400, 0.16, 0.7, 1.1, 0, 0 },
        { 260, 0, 0.03, 0.0, 7000, 0.5, 3000, 0.05, 0.3, 1.5, 0, 0 },    { 210, 380, 0.03, 0.0, 3500, 1.2, 1500, 0.07, 0.4, 1.5, 1, 0.18 } };
    const auto& p = ps[v];
    Biquad bp, hp; bp.set (Biquad::BP, c.sr, p.nBP, p.nQ); hp.set (Biquad::HP, c.sr, p.nHP, 0.7);
    double ph1 = 0, ph2 = 0;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i), k = 1.0 + p.sweep * std::exp (-t / 0.02);
        ph1 += p.f1 * k / c.sr; ph2 += p.f2 * k / c.sr;
        double tone = 0.6 * std::sin (twoPi * ph1) + (p.f2 > 0 ? 0.4 * std::sin (twoPi * ph2) : 0.0);
        tone *= std::exp (-t / p.toneDec);
        const double nz = hp.process (bp.process (c.noise())) * std::exp (-t / p.nDec) * 2.0;
        c.d[(size_t) i] = (float) (p.toneMix * tone + p.noiseMix * nz + c.noise() * 0.3 * std::exp (-t / 0.002));
    }
    addVerb (c, p.verb, p.gate);
}

inline void rim (Ctx& c, int v)
{
    struct P { double f1, f2, dec, noise, nf; };
    static const P ps[] = { { 1700, 480, 0.012, 1.0, 4000 }, { 1650, 0, 0.008, 0.2, 3000 }, { 2400, 900, 0.01, 0.6, 5000 }, { 520, 1250, 0.03, 0.8, 1800 } };
    const auto& p = ps[v];
    Biquad bp; bp.set (Biquad::BP, c.sr, p.nf, 1.0);
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        double s = (0.6 * (v == 1 ? sq (p.f1, t) * 0.6 : std::sin (twoPi * p.f1 * t)) + (p.f2 > 0 ? 0.5 * std::sin (twoPi * p.f2 * t) : 0.0)) * std::exp (-t / p.dec);
        s += bp.process (c.noise()) * p.noise * std::exp (-t / 0.004);
        c.d[(size_t) i] = (float) s;
    }
}

inline void clap (Ctx& c, int v)
{
    struct P { double f, q, spacing, tail; int verb; double gate; };
    static const P ps[] = { { 1100, 1.0, 0.012, 0.09, 0, 0 }, { 1000, 1.5, 0.010, 0.12, 0, 0 }, { 1300, 1.2, 0.008, 0.18, 0, 0 },
                            { 1100, 1.2, 0.010, 0.08, 1, 0.3 }, { 900, 0.8, 0.014, 0.25, 2, 0 }, { 2200, 1.0, 0.005, 0.05, 0, 0 } };
    const auto& p = ps[v];
    Biquad bp, bp2; bp.set (Biquad::BP, c.sr, p.f, p.q); bp2.set (Biquad::BP, c.sr, p.f * 1.6, p.q);
    const int bursts = v == 4 ? 5 : 3;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        double e = 0;
        for (int b = 0; b < bursts; ++b) { const double tb = b * p.spacing; if (t >= tb) e += std::exp (-(t - tb) / 0.004); }
        const double tt = bursts * p.spacing;
        if (t >= tt) e += 0.7 * std::exp (-(t - tt) / p.tail);
        const float nz = c.noise();
        double s = bp.process (nz) * 2.0;
        if (v == 4) s += bp2.process (nz) * 1.2;
        c.d[(size_t) i] = (float) (s * e);
    }
    addVerb (c, p.verb, p.gate);
}

inline void hat (Ctx& c, int v, bool open)
{
    struct P { double k, noise, hp, bp, dec, attack; };
    static const P closed[] = { { 1.0, 0.4, 7000, 9000, 0.025, 0 }, { 1.0, 0.15, 7500, 10000, 0.04, 0 }, { 1.15, 0.7, 8000, 11000, 0.035, 0 },
                                { 0.9, 0.5, 6000, 8000, 0.03, 0 }, { 1.3, 0.3, 9000, 12000, 0.012, 0 }, { 1.2, 0.5, 8500, 10000, 0.02, 0 },
                                { 1.0, 0.95, 5000, 8000, 0.05, 0.008 } };
    static const P opened[] = { { 1.0, 0.4, 7000, 9000, 0.25, 0 }, { 1.0, 0.15, 7500, 10000, 0.45, 0 }, { 1.15, 0.7, 8000, 11000, 0.35, 0 },
                                { 0.9, 0.5, 6000, 8000, 0.3, 0 }, { 1.3, 0.3, 9000, 12000, 0.18, 0 }, { 1.2, 0.5, 8500, 10000, 0.22, 0 },
                                { 1.1, 0.8, 6000, 9000, 0.6, 0.004 } };
    const auto& p = open ? opened[v] : closed[v];
    Biquad hp, bp; hp.set (Biquad::HP, c.sr, p.hp, 0.7); bp.set (Biquad::BP, c.sr, p.bp, 0.8);
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        const double raw = (1.0 - p.noise) * metal (t, p.k) + p.noise * c.noise();
        const double env = (p.attack > 0 ? juce::jmin (1.0, t / p.attack) : 1.0) * std::exp (-t / p.dec);
        c.d[(size_t) i] = (float) (bp.process (hp.process ((float) raw)) * env * 2.5);
    }
}

inline void crash (Ctx& c, int v)
{
    struct P { double k, noise, hp, dec, drive; };
    static const P ps[] = { { 1.1, 0.6, 4000, 0.6, 1 }, { 1.0, 0.3, 5000, 0.9, 1 }, { 1.25, 0.7, 3500, 1.0, 1 }, { 1.4, 0.6, 5000, 0.25, 1 }, { 0.8, 0.5, 2500, 0.7, 3 } };
    const auto& p = ps[v];
    Biquad hp; hp.set (Biquad::HP, c.sr, p.hp, 0.7);
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        double s = hp.process ((float) ((1.0 - p.noise) * metal (t, p.k) + p.noise * c.noise()));
        s = sat (s * 1.5, p.drive);
        c.d[(size_t) i] = (float) (s * std::exp (-t / p.dec) * juce::jmin (1.0, t / 0.002));
    }
}

inline void ride (Ctx& c, int v)
{
    struct P { double k, ping, pingAmt, dec; };
    static const P ps[] = { { 1.3, 3200, 0.2, 0.5 }, { 1.6, 4100, 0.25, 0.7 }, { 1.3, 2400, 0.6, 0.6 } };
    const auto& p = ps[v];
    Biquad bp; bp.set (Biquad::BP, c.sr, 5000, 1.0);
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        c.d[(size_t) i] = (float) (bp.process ((float) metal (t, p.k)) * std::exp (-t / p.dec) * 1.5
                                   + p.pingAmt * (std::sin (twoPi * p.ping * t) + 0.5 * std::sin (twoPi * p.ping * 1.48 * t)) * std::exp (-t / (p.dec * 0.6)));
    }
}

inline void tom (Ctx& c, int v, double pitch)
{
    struct P { double fb, sweep, sweepT, dec, noise, drive; int verb; };
    static const P ps[] = { { 120, 0.5, 0.04, 0.22, 0.05, 1.0, 0 }, { 110, 0.2, 0.06, 0.45, 0.02, 1.0, 0 }, { 125, 0.6, 0.03, 0.3, 0.1, 1.3, 0 },
                            { 140, 1.5, 0.12, 0.4, 0.15, 2.0, 0 }, { 110, 0.6, 0.04, 0.3, 0.05, 1.4, 1 }, { 300, 2.5, 0.25, 0.5, 0.0, 1.0, 0 },
                            { 160, 0.3, 0.02, 0.18, 0.03, 1.0, 0 } };
    const auto& p = ps[v];
    Biquad lp; lp.set (Biquad::LP, c.sr, 2500, 0.7);
    double ph = 0;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        const double f = v == 5 ? p.fb * pitch * (0.25 + p.sweep * std::exp (-t / p.sweepT)) : p.fb * pitch * (1.0 + p.sweep * std::exp (-t / p.sweepT));
        ph += f / c.sr;
        double s = sat (std::sin (twoPi * ph) * std::exp (-t / p.dec), p.drive);
        s += lp.process (c.noise()) * p.noise * std::exp (-t / 0.03);
        c.d[(size_t) i] = (float) s;
    }
    addVerb (c, p.verb, 0.35);
}

inline void cowbell (Ctx& c, int v)
{
    struct P { double f1, f2, bp, dec; };
    static const P ps[] = { { 540, 800, 2640, 0.15 }, { 587, 845, 2000, 0.12 }, { 900, 1350, 3000, 0.1 } };
    const auto& p = ps[v];
    Biquad bp; bp.set (Biquad::BP, c.sr, p.bp, 2.0);
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        c.d[(size_t) i] = (float) (bp.process ((float) (0.5 * sq (p.f1, t) + 0.5 * sq (p.f2, t)))
                                   * (0.6 * std::exp (-t / 0.02) + 0.4 * std::exp (-t / p.dec)) * 2.0);
    }
}

inline void conga (Ctx& c, int v, double pitch)
{
    struct P { double f, sweep, sweepT, dec, noise; };
    static const P ps[] = { { 300, 0.3, 0.01, 0.12, 0.0 }, { 320, 0.05, 0.01, 0.25, 0.0 }, { 420, 0.2, 0.01, 0.3, 0.3 }, { 300, 0.6, 0.005, 0.06, 0.6 } };
    const auto& p = ps[v];
    Biquad bp; bp.set (Biquad::BP, c.sr, v == 2 ? 3500 : 1500, 1.0);
    double ph = 0;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        ph += p.f * pitch * (1.0 + p.sweep * std::exp (-t / p.sweepT)) / c.sr;
        double s = std::sin (twoPi * ph) * std::exp (-t / p.dec);
        s += bp.process (c.noise()) * p.noise * std::exp (-t / (v == 2 ? 0.15 : 0.01));
        c.d[(size_t) i] = (float) s;
    }
}

inline void shaker (Ctx& c, int v)
{
    struct P { double hp, attack, dec; };
    static const P ps[] = { { 6000, 0.005, 0.03 }, { 5000, 0.02, 0.05 }, { 8000, 0.001, 0.015 } };
    const auto& p = ps[v];
    Biquad hp; hp.set (Biquad::HP, c.sr, p.hp, 0.7);
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        c.d[(size_t) i] = (float) (hp.process (c.noise()) * juce::jmin (1.0, t / p.attack) * std::exp (-t / p.dec));
    }
}

inline void tamb (Ctx& c, int v)
{
    Biquad hp; hp.set (Biquad::HP, c.sr, 7000, 0.7);
    const double dec = v == 1 ? 0.25 : 0.09, k = v == 2 ? 2.6 : 2.0;
    for (int i = 0; i < c.n(); ++i)
    {
        const double t = c.t (i);
        double env = std::exp (-t / dec);
        if (v == 2) env *= 0.6 + 0.4 * std::abs (std::sin (twoPi * 14.0 * t)); // jingle shimmer
        c.d[(size_t) i] = (float) (hp.process ((float) (0.6 * c.noise() + 0.4 * metal (t, k))) * env);
    }
}

inline double lengthFor (Cat cat, int v)
{
    switch (cat)
    {
        case Kick:  return v == 1 ? 1.8 : v == 9 ? 1.8 : v == 6 ? 0.6 : 0.7;
        case Snare: return v == 7 ? 2.2 : v == 6 ? 0.5 : v == 3 ? 0.6 : 0.45;
        case Rim:   return 0.15;
        case Clap:  return v == 4 ? 2.0 : v == 3 ? 0.45 : 0.6;
        case HatC:  return 0.25;
        case HatO:  return v == 6 ? 2.6 : 1.6;
        case Crash: return v == 3 ? 1.2 : 3.5;
        case Ride:  return 2.6;
        case Tom:   return v == 4 ? 0.5 : v == 1 ? 1.6 : 1.0;
        case Cowbell: return 0.6;
        case Conga: return 0.8;
        case Shaker: return 0.2;
        case Tamb:  return v == 1 ? 1.2 : 0.5;
        default:    return 1.0;
    }
}
} // namespace detail

inline juce::AudioBuffer<float> renderSound (Cat cat, int v, double pitch, double sr = 48000.0)
{
    using namespace detail;
    Ctx c (sr, lengthFor (cat, v), 1982 + cat * 97 + v * 13);
    switch (cat)
    {
        case Kick: kick (c, v); break;
        case Snare: snare (c, v); break;
        case Rim: rim (c, v); break;
        case Clap: clap (c, v); break;
        case HatC: hat (c, v, false); break;
        case HatO: hat (c, v, true); break;
        case Crash: crash (c, v); break;
        case Ride: ride (c, v); break;
        case Tom: tom (c, v, pitch); break;
        case Cowbell: cowbell (c, v); break;
        case Conga: conga (c, v, pitch); break;
        case Shaker: shaker (c, v); break;
        case Tamb: tamb (c, v); break;
        default: break;
    }
    const int n = c.n();
    juce::AudioBuffer<float> buf (1, n);
    buf.copyFrom (0, 0, c.d.data(), n);
    if (const float pk = buf.getMagnitude (0, n); pk > 0) buf.applyGain (0.9f / pk);
    const int fade = juce::jmin (n, 512);
    buf.applyGainRamp (0, n - fade, fade, 1.0f, 0.0f);
    return buf;
}

// 8-bit mu-law round trip (companding DAC character)
inline float mulaw8 (float x)
{
    x = juce::jlimit (-1.0f, 1.0f, x);
    const float s = x < 0 ? -1.0f : 1.0f;
    float y = std::log1p (255.0f * std::abs (x)) / std::log (256.0f);
    y = std::round (y * 127.0f) / 127.0f;
    return s * (std::pow (256.0f, y) - 1.0f) / 255.0f;
}
} // namespace kit82
