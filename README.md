# Kit82 — 80s drum computer (AU / VST3)

LinnDrum-style drum machine plugin. 16 pads, 92 synthesized 80s sounds (no third-party samples),
9 kit presets, per-pad user samples, and an authentic 8-bit µ-law / 28 kHz DAC character stage.

Works in: **Logic Pro (AU, macOS)** · **Ableton Live 12 (VST3, Windows + macOS)** · any VST3/AU host.

## Get binaries without building (recommended)
Push this folder to a GitHub repo → **Actions** tab → `build` runs automatically and produces:
- `Kit82-Windows-VST3` → copy `Kit82.vst3` to `C:\Program Files\Common Files\VST3\`
- `Kit82-macOS-AU-VST3` → `Kit82.component` → `~/Library/Audio/Plug-Ins/Components/`,
  `Kit82.vst3` → `~/Library/Audio/Plug-Ins/VST3/`, then run once: `xattr -cr ~/Library/Audio/Plug-Ins` (unsigned build)

## Build locally
Requires CMake ≥ 3.22. JUCE 8.0.9 is fetched automatically.

macOS (Xcode CLT):
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```
The AU and VST3 are copied into your plug-in folders automatically. In Logic: Instrument slot → AU Instruments → Paris → Kit82.

Windows (Visual Studio 2022 with "Desktop development with C++"):
```
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```
Output: `build\Kit82_artefacts\Release\VST3\Kit82.vst3` → copy to `C:\Program Files\Common Files\VST3\`.
In Ableton: Options → Preferences → Plug-ins → enable "Use VST3 Plug-in System Folders" → Rescan.
Static CRT is used, so no Visual C++ redistributable is needed on the target machine.

## Note map (GM; Ableton C1 = 36)
| Pad | Note | Pad | Note | Pad | Note | Pad | Note |
|---|---|---|---|---|---|---|---|
| Kick | 36 (35) | Snare | 38 (40) | Rim | 37 | Clap | 39 |
| Hat Closed | 42 (44) | Hat Open | 46 | Crash | 49 (57) | Ride | 51 (59) |
| Tom Lo | 41 | Tom Mid | 45 | Tom Hi | 48 | Cowbell | 56 |
| Conga Lo | 64 | Conga Hi | 62 | Shaker | 69 | Tamb | 54 |

Closed hat chokes the open hat.

## Sounds (per pad "Sound" menu, automatable)
- **Kick (10):** Linn, 808 Long, 808 Short, 909, DMX, Simmons, Gated Room, Synth Pop, Tight Funk, Arena
- **Snare (12):** Linn, Linn Tuned Up, 808, 909, DMX, Simmons, Gated '85, Power Ballad, Piccolo, Fat Low, Electro, Crack
- **Rim (4):** Linn, 808, 909, Sidestick
- **Clap (6):** Linn, 808, 909, Gated Clap, Big Stack, Snap
- **Hats closed (7) / open (7):** Linn, 808, 909, DMX, Tick, Pop, Shaker Hat / Sizzle
- **Crash (5):** Linn, 808 Cymbal, 909 Crash, Splash, China Trash · **Ride (3):** Linn, 909 Ride, Bell
- **Toms (7 × 3 pitches):** Linn, 808, 909, Simmons, Gated, Syndrum, Roto
- **Cowbell (3), Congas (4 × 2), Shaker (3), Tamb (3)**

**Kits:** Linn · 808 · 909 · DMX · Simmons · Gated '85 · Synth Pop · Power Ballad · Funk Machine

The names describe a style. All sounds are original synthesis, not samples of those machines.

## Character section
- **8-bit:** µ-law 8-bit companding, as in the early-80s sample-playback machines
- **DAC Rate:** 8–48 kHz sample-and-hold (28 kHz default). Lower = grittier and more aliased
- **Filter:** output reconstruction low-pass
- **Vel Sens:** 0 = machine-flat hits, 1 = full velocity

## Own samples
Drop a WAV/AIFF/FLAC on any pad, or use "Load sample…". It goes through the same character stage.
File paths are saved with the project. Choosing a Sound from the menu or clicking "Built-in" goes back to synthesis.

## Kit82Render (WAV export)
`build/Kit82Render_artefacts/Release/Kit82Render "Kit82 Samples"` exports every sound as WAV
(clean + "(8bit)" character version), e.g. for an Ableton Drum Rack.

## Code layout
- `Source/DrumSynth.h`: all synthesis recipes, variant names, kit presets, gated/hall reverb
- `Source/PluginProcessor.*`: voices, DAC/companding playback, MIDI, state
- `Source/PluginEditor.*`: UI

To add a sound, append a name to `variantNames()` and a parameter row in that category's table.
