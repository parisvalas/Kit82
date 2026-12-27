# Kit82 — 80s drum computer (AU / VST3)

80s drum machine plugin. 16 pads, 92 synthesized 80s sounds (no third-party samples),
9 kit presets, per-pad user samples, and an authentic 8-bit µ-law / 28 kHz DAC character stage.

Works in: **Logic Pro (AU, macOS)** · **Ableton Live 12 (VST3, Windows + macOS)** · any VST3/AU host.

## Installers
Every push to `main` builds `Kit82-macOS-Installer.pkg` and `Kit82-Windows-Setup.exe` (Actions tab, bottom of the run).
Pushing a tag such as `v1.0.0` also publishes them as a GitHub release.

## Build locally
Requires CMake ≥ 3.22. JUCE 8.0.9 is fetched automatically.

macOS (Xcode CLT):
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```
The AU and VST3 are copied into your plug-in folders automatically. In Logic: Instrument slot → AU Instruments → Paris Valas Audio → Kit82.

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
- **Kick (10):** Classic, Boom Long, Boom Short, Club, Street, Hex, Gated Room, Synth Pop, Tight Funk, Arena
- **Snare (12):** Classic, Classic High, Boom, Club, Street, Hex, Gated '85, Power Ballad, Piccolo, Fat Low, Electro, Crack
- **Rim (4):** Classic, Boom, Club, Sidestick
- **Clap (6):** Classic, Boom, Club, Gated Clap, Big Stack, Snap
- **Hats closed (7) / open (7):** Classic, Boom, Club, Street, Tick, Pop, Shaker Hat / Sizzle
- **Crash (5):** Classic, Boom Cymbal, Club Crash, Splash, China Trash · **Ride (3):** Classic, Club Ride, Bell
- **Toms (7 × 3 pitches):** Classic, Boom, Club, Hex, Gated, Zap, Tuned
- **Cowbell (3), Congas (4 × 2), Shaker (3), Tamb (3)**

**Kits:** Classic · Boom · Club · Street · Hex · Gated '85 · Synth Pop · Power Ballad · Funk Machine

All sounds are original synthesis. No samples are used.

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

## Signing the Mac installer
Add these repository secrets (Settings > Secrets and variables > Actions). Until they exist, Mac builds are unsigned.

- `MAC_CERTS_P12`: your Developer ID Application and Developer ID Installer certificates exported together as a .p12, then base64 encoded (`base64 -i certs.p12 | pbcopy`)
- `MAC_CERTS_PASSWORD`: the password you gave the .p12
- `APPLE_ID`, `APPLE_TEAM_ID`, and `APPLE_APP_PASSWORD` (an app-specific password from account.apple.com)
