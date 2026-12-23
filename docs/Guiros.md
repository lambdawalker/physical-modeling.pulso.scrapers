# Six velocity-sensitive güiros

[Player guide](../README.md) · [Listen to the six voices](../Demos/Guiros.wav) · [Original model](Model.md)

Try MIDI 36 at velocities 30 and 118 on **Guiro Claro**, then **Guiro Metal**. On Claro, a deflected stick briefly lifts and catches on the next ridges. On Metal, the rake spreads the impact over several tips. Both the loudness and the distribution of energy across resonances change with the stroke.

The instrument menu combines all 18 bodies. For automation, **Profile** keeps its original 0–11 range. **Guiro voice** is a new parameter at index 4564. It defaults to 0, which follows Profile. Values 1–6 take precedence while leaving the underlying Profile value intact. Picking any original body in the editor returns Guiro voice to 0. No keys or saved execution slots moved.

## What the recordings tell us

The private Hand Percussions sets 1–6 each supplied twelve indexed pitches, MIDI 60–71, at ten velocities with three takes each. That gave 2,160 audible güiro renders. The other ranges labeled maracas and shekere were excluded. The source identified only the last instrument as metal. The names, gourd construction for 1–5, ridge and tine counts, and roughness are modeling choices.

| Set | Surco voice | Modeled contact | Ridges | Demo start |
|---:|---|---|---:|---:|
| 1 | Guiro Claro | One tip | 23 | 0 s |
| 2 | Guiro Liso | One tip | 28 | 3 s |
| 3 | Guiro Vivo | One tip | 26 | 6 s |
| 4 | Guiro Sol | One tip | 31 | 9 s |
| 5 | Guiro Seda | One tip | 34 | 12 s |
| 6 | Guiro Metal | Seven tines | 68 | 15 s |

The source keys had no verified stroke labels. For a repeatable comparison, the probe pairs them in order with Surco notes 36, 37, 42, 43, 45, 46, 38, 39, 52, 53, 48 and 54. These are approximate gesture matches used only in the analysis. The player’s note map stays the same.

## How the model works

Takes 1 and 2 provided 1,440 renders for fitting. Each file is stereo 24-bit PCM at 48 kHz with 100 ms of pre-roll. The analysis uses the left channel, a 20 ms Hann window and 2.5 ms hops. Each key contributes equally to the spectral estimates. The three anchor bands use velocity pairs 1/15, 57/71 and 113/127. The other velocities help assess the curve between anchors.

The [fitter](../tools/guiro_fit.py) estimates 24 nonnegative modal weights per anchor, relative soft and medium levels, and applies per-body corrections for contact width and output level. The [generated header](../Source/Guiros.hpp) contains coefficients only. At contact, [Scrape](../Source/Scrape.hpp) interpolates the modal powers and scales the work of the new stroke. Existing shell vibration continues. A bending stick stores part of the impact and releases it in irregular pulses and rubbing noise. The metal rake unloads more diffusely. Ridge crossings still follow the player's trajectory, speed and pressure. The audio thread uses fixed storage and never opens a recording.

## Checks on take 3

The table gives median absolute error across 720 held-out renders. Takes come from the same library and may share underlying sounds. This measures agreement with that library. It cannot establish how accurately the instrument reproduces a different live player.

| Comparison | Relative level (dB) | Energy span (ms) | Brightness (Hz) | Ridge contrast (dB) | Onset (ms) | Tail (ms) |
|---|---:|---:|---:|---:|---:|---:|
| Cuban Gourd for 1–5, Merengue Mid for 6 | 3.52 | 45 | 2,406 | 2.62 | 15 | 18 |
| Closest original body per set and measurement | 3.50 | 32 | 894 | 1.85 | 13 | 9 |
| Six new voices | **1.22** | **31.5** | **543** | 2.00 | 13 | 13 |

The second row chooses among the original twelve using only the two fitting takes. It can use a different body for each measurement. The largest gains were in velocity response and brightness. The closest originals still had a small advantage in ridge contrast and a 4 ms advantage in tail timing. Duration depends on the editable stroke, so the fit keeps the factory timings instead of forcing a fixed sample length.

| Voice | Level error (dB) | Brightness error (Hz) | Ridge contrast error (dB) |
|---|---:|---:|---:|
| Claro | 1.57 | 443 | 2.67 |
| Liso | 1.28 | 640 | 1.87 |
| Vivo | 1.55 | 818 | 3.97 |
| Sol | 1.03 | 411 | 2.10 |
| Seda | 1.18 | 715 | 2.10 |
| Metal | 0.93 | 376 | 0.45 |

Level is the energy in dB relative to velocity 127 on the same key. Brightness is the median active-frame power centroid. Ridge contrast compares the 90th and 10th percentiles of half-millisecond first-difference energy within active frames. Onset, span and tail use the times to 5%, from 5% to 95%, and from 95% to 99.5% of total energy.

## Reproduce the checks

The source audio remains private. To repeat the fit with authorized local renders, name files `SET-NOTE-VELOCITY-TAKE.wav`, for example `1-60-1-1.wav`. Use two-second renders at velocities 1, 15, 29, 43, 57, 71, 85, 99, 113 and 127. From a checkout with submodules initialized, run the following commands with the recordings directory in `INPUT`.

```sh
export OPENBLAS_NUM_THREADS=1
uv run tools/guiro_fit.py "$INPUT" --write /tmp/Guiros.hpp
diff -u Source/Guiros.hpp /tmp/Guiros.hpp
c++ -O3 -std=c++20 -ISource -ISource/vendor/pulso/common/include tools/guiro_probe.cpp -o /tmp/guiro_probe
uv run tools/guiro_fit.py "$INPUT" --probe /tmp/guiro_probe
```

The probe renders the compiled coefficients. To hear them without the private data, build the stereo VST3 and run `uv run Demos/guiros.py bin/Surco.vst3` followed by `uv run Demos/listen.py`. The six demo clips share a single gain adjustment.
