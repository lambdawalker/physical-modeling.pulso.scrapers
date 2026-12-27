# Surco · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:57:15.626015+00:00 · source `f48eb1f2fa45` · plug-in SHA-256 `4a536f5a2ab0b19cfabefdb7f78538b756891480af4e32d02aadd790ce2765bf`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| provisional | 6 | 0.3986 | 0.3986 | +0.0000 | 0.3130 | 0.6737 | 0.75 |

## Strokes

54 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| hand-percussions-set-3 | 60 | Guiro 3 | 36 | Guiro voice 3 | provisional | 0.4470 | +0.0000 | 6673 → 6622 | 105 → 295 | 0.1359 | 0.5668 |
| hand-percussions-set-4 | 60 | Guiro 4 | 36 | Guiro voice 4 | provisional | 0.4368 | +0.0000 | 6435 → 6386 | 100 → 280 | 0.1970 | 0.2089 |
| hand-percussions-set-1 | 60 | Guiro 1 | 36 | Guiro voice 1 | provisional | 0.4160 | +0.0000 | 6044 → 5321 | 355 → 290 | 0.1994 | 0.6520 |
| hand-percussions-set-5 | 60 | Guiro 5 | 36 | Guiro voice 5 | provisional | 0.3951 | +0.0000 | 6938 → 6388 | 205 → 290 | 0.1138 | 0.4056 |
| hand-percussions-set-2 | 60 | Guiro 2 | 36 | Guiro voice 2 | provisional | 0.3930 | +0.0000 | 5623 → 5446 | 135 → 290 | 0.2056 | 0.1895 |
| hand-percussions-set-6 | 60 | Metal Guiro | 36 | Guiro voice 6 | provisional | 0.3037 | +0.0000 | 10258 → 9799 | 235 → 290 | 0.0604 | 0.0943 |

## Reproduce

Run `Pulso/tools/benchmark/run Surco` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
