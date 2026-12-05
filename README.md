# Polivoks 1982 for Schwung

A circuit-informed Polivoks 1982 sound generator for
[Schwung](https://github.com/charlesvestal/schwung) on the Ableton Move.

The original Polivoks is duophonic: two free-running VCOs share one filter, one
VCA and one pair of envelopes. This module keeps that behaviour and adds an
optional true-polyphonic mode with 2, 4, 8 or 16 complete voices. Poly is off by
default; the 1-voice and 2-voice modes are the hardware-faithful paths.

The DSP is the same engine used by the Polivoks 1982 VST3/MPC release: five
waveforms, a 4x-oversampled K140UD12-style state-variable filter, looping
filter/amp ADSRs, four-shape LFO, X-MOD, glide, pitch bend and the 1982
keyboard-tracking/velocity/pedal extras.

## Pages

The stock Schwung hierarchy editor gives the module six pages:

| Page | Controls |
|---|---|
| **Polivoks 1982** | Program, Volume, Tune, Glide, Voice, Bend Range, Poly, Voices |
| **VCO** | VCO1 wave/octave/level/LFO depth, VCO2 wave/octave/detune/level |
| **MOD** | LFO shape/rate/VCA depth, LFO>VCO2, Noise, X-MOD, Key Track, Velocity |
| **FILTER** | Cutoff, Resonance, Filter Mode, Env Amount, LFO>VCF, Pedal |
| **F ENV** | Filter Attack/Decay/Sustain/Release/Loop |
| **A ENV** | Amp Attack/Decay/Sustain/Release/Loop, Gate On |

Turn a knob to edit, press the knob to open enum choices, and use Back to leave
a page. The preset browser exposes the eight factory programs; the host's
**My Presets** page saves the module state.

### Poly mode

- **Poly** is off by default.
- **Voices** selects 2, 4, 8 or 16 complete voices (each has its own VCO pair,
  filter, VCA and both envelopes).
- When every voice is held, the oldest voice is stolen.
- Switching Poly or Voices clears held notes to prevent stuck voices.
- On the development desktop, 8 voices cost about 0.9% of one core and 16 about
  1.5% (5-second benchmark, 128-frame blocks). The Move's Cortex-A72 is much
  slower, so treat those as relative figures and use the CPU meter. 8 voices is
  the default; 16 is available for short, sparse parts. The engine is still 4x
  oversampled per voice.

## Install

### Download

Install `polivoks-1982-module.tar.gz` from the
[latest release](https://github.com/tkleisas/schwung-polivoks/releases/latest)
through the Schwung Manager or the desktop installer. The manager unpacks it
into `modules/sound_generators/polivoks-1982`.

### Build and install

Build the module tarball, then install `dist/polivoks-1982-module.tar.gz`
through the Schwung Manager.

### SSH

```bash
./scripts/build.sh
./scripts/deploy.sh movedevice     # or move.local
```

The deploy script uploads to temporary names and atomically renames `dsp.so`;
never copy a new `dsp.so` over a live one directly. Reload the slot (or restart
the Shadow UI) after deploying.

## Build

The build uses Docker with Ubuntu 22.04, matching the Move's glibc 2.35.
You need Docker on the build machine; the repository has no other host
dependencies:

```bash
./scripts/build.sh
```

It runs the native plugin ABI smoke test first, then cross-compiles `dsp.so`
for aarch64 with the C++ runtime linked statically. Output:

```
dist/polivoks-1982/
  dsp.so
  module.json
  README.md
  LICENSE
  LICENSES/SCHWUNG-MIT.txt
  polivoks_loadtest
dist/polivoks-1982-module.tar.gz
```

`polivoks_loadtest` is an optional on-device loader test; it is not needed for
normal use.

To regenerate the parameter table and `ui_hierarchy` after changing
`tools/gen_params.py`:

```bash
python3 tools/gen_params.py
```

## Implementation notes

- `src/dsp/PolivoksDsp.h` is the shared, allocation-free DSP.
- `src/dsp/PolivoksEngine.h/.cpp` is the engine and voice allocator. It uses
  fixed-size program and voice arrays; no heap allocation on the audio path.
- `src/dsp/polivoks_plugin.cpp` is the Schwung `plugin_api_v2` wrapper. The
  instance pool is static; `create_instance` and `render_block` never allocate.
- All parameters are exposed through `get_param("ui_hierarchy")` and
  `get_param("chain_params")`; `state` is a compact `PLV1;...` blob for save and
  restore.
- The 41 parameters match the VST/MPC release. New parameters are appended
  after Pedal, so existing projects and parameter indices remain compatible.

## Licenses

- Module integration and DSP: **MIT**, copyright bokontep.
- Schwung plugin API header: **MIT**, copyright Charles Vestal; see
  `LICENSES/SCHWUNG-MIT.txt`.

“Polivoks” / “Поливокс” is the name of the original Formanta instrument and is
used here descriptively. This project is not affiliated with Formanta, the
Vector enterprise, Ableton, or the original designers.
