# How the scraper responds

[Play Surco](../README.md) · [Listen to the A/B pairs](../Demos/Articulations.wav) · [Video references](Measurements.md) · [Numerical observations](StrokeMetrics.csv)

Try the **G** turn on Cuban Gourd. The stick eases off the surface and digs in again on the way back. On steel, a rake keeps more tines in contact through a turn. Play a quiet **U** cut and follow it with a hard one. Increasing velocity adds bite to the attack, while light strokes keep a bed of friction underneath.

## Listen to both builds

The first three seconds of each pair use Surco `c26d102`. The next three use `0469b19`. The same MIDI and controls drive both VST3s. Each three-second phrase has the same RMS level. Individual notes retain their relative dynamics. Room is off. Only Surco appears in this audio.

| Start | Revised | What to listen for |
|---|---|---|
| 0 s | 3 s | Gourd returns, the quiet part of the reversal and two short cuts |
| 6 s | 9 s | Merengue Pro cuts at velocities 18 through 126 and back down |
| 12 s | 15 s | Down, up, swish and flip with the Pro comb at 27° |
| 18 s | 21 s | Merengue Mid at 22°, first open and then damped with CC22 |
| 24 s | 27 s | Notes held for 15, 100, 300 and 930 ms with CC24 enabled |
| 30 s | 33 s | Matched, wood stick, steel comb, wire brush and nylon on the same shell |

Use `python3 Demos/listen.py` for separate A/B buttons. [The render script](../Demos/articulations.py) also accepts the two VST3 bundle paths, earlier build first. The five-tool phrase tests Surco's own choices. The reference player provides no labeled recording for each of those five implements.

## What changed

The earlier engine gave every body the same timing and velocity curve. The new model uses distinct travel times for steel and separate force curves for taps, cuts and sustained scrapes. Energy stored during initial contact spreads into a short train of rubbing sounds as the tines unload. Grip changes this decay and the relative strength of the shell. [Scrape.hpp](../Source/Scrape.hpp) computes each contact. Surco plays no captured sounds.

**CC24** values 64–127 make the scraper lift on note-off on the sending MIDI channel. Values 0–63 restore one-shots for subsequent notes. The choice is latched at note-on. CC121 clears the switch. Remapping CC24 to another control takes priority. Simultaneous on/off triggers still give a complete stroke. Grooves and rolls keep their original key-release behavior and fit the longer strokes to the available beat.

At the standard **45°** setting, the factory profiles preserve the brightness of the real instruments in the videos. With a multi-tine tool, a shallower angle now softens upper frequencies. The second comparison uses **27° on Merengue Pro** and **22° on Merengue Mid** in both versions. These are suggested playback settings. The actual angles used by the recorded players are unknown.

## Benchmark

I ran [D’Pinga Güiro](http://pulpoaudio.pulponet.de/?page_id=180) and [D’Pinga 2 Güira](http://pulpoaudio.pulponet.de/?page_id=184) in the Windows VST3 edition of [Tentacle](http://pulpoaudio.pulponet.de/?page_id=115) under Wine. A MIDI sweep from 0 through 127 found 21 sounding güiro keys and 19 güira keys per program. The separate hit at 67 is included. The [güira manual](http://pulpoaudio.pulponet.de/wp-content/uploads/2021/11/DPinga2_Guira_Manual.pdf) identifies programs 1 and 2 as one instrument with and without a sponge and programs 3 and 4 as the other pair.

- **5,432 reference performances** cover 97 program and note combinations. Each has 11 velocities × four repeats at full length and three shorter holds × four repeats at velocity 96. All returned finite, non-silent audio and ended in silence.
- The velocity sweep used 12, 24, 36, 48, 60, 72, 84, 96, 108, 120 and 127. Comparing gain-normalized outputs within each key found four distinct takes at every velocity. Changes in the take groups occurred at four sampled levels for every güiro note and six for every güira note. These measurements establish coverage of the layers, without finding exact switch thresholds.
- The timing and touch estimates used velocities 12, 36, 60, 84, 108 and 127. The table reports **24, 48, 72, 96 and 120**, plus the separate short holds. This is a controlled comparison during development. Some velocities share recordings, and the same library informed the mapping and tuning. An independent performance test is still needed for generalization.
- Surco uses its default Matched tool, 38% variation, 50% pressure and Room off. Each case starts from the same engine seed and plays four consecutive repeats without resetting between them. The default 45° column uses the same speed, length and damping choices as the shallow column. CC24 is sent in both builds. The earlier engine ignores it. Full-length notes finish before key release in either build.

Each number is the **median absolute difference** between the reference and the indicated build. Lower values indicate closer agreement for that measurement. The comparisons do not measure perceived realism.

| Measurement | Cases | Earlier 45° | Revised 45° | Earlier shallow | Revised shallow |
|---|---:|---:|---:|---:|---:|
| Energy span (ms) | 485 | 62.39 | 12.81 | 62.27 | 12.67 |
| Attack (ms) | 485 | 8.80 | 2.05 | 8.80 | 2.05 |
| Late decay (ms) | 485 | 14.60 | 8.55 | 14.58 | 8.48 |
| Velocity response (dB) | 485 | 2.19 | 0.69 | 2.17 | 0.68 |
| Repeat level spread (dB) | 485 | 0.20 | 0.18 | 0.20 | 0.17 |
| Repeat span spread (ms) | 485 | 4.96 | 3.15 | 4.97 | 3.17 |
| Middle energy (dB) | 485 | 1.94 | 1.17 | 1.94 | 1.16 |
| Centroid (Hz) | 485 | 1884.94 | 1879.57 | 1508.00 | 356.88 |
| Muted minus open (dB) | 190 | 2.32 | 1.57 | 2.30 | 1.67 |
| Short note lengths (ms) | 291 | 36.20 | 4.47 | 36.26 | 4.57 |
| Gourd reversal middle energy (dB) | 30 | 8.93 | 3.26 | 8.93 | 3.26 |
| Gourd double attacks (ms) | 30 | 25.47 | 6.69 | 25.47 | 6.69 |
| Gourd single attacks (ms) | 75 | 10.79 | 2.17 | 10.79 | 2.17 |
| Steel hit (ms) | 20 | 11.17 | 3.29 | 11.18 | 3.38 |
| Tips (ms) | 80 | 11.50 | 9.15 | 11.50 | 8.96 |
| Cuts (ms) | 40 | 68.10 | 8.84 | 68.07 | 9.43 |
| Short (ms) | 40 | 178.59 | 19.81 | 178.58 | 20.05 |
| Medium (ms) | 40 | 360.15 | 80.62 | 360.19 | 80.12 |
| Long (ms) | 40 | 530.69 | 86.70 | 530.92 | 87.13 |
| Swishes (ms) | 60 | 117.15 | 43.24 | 117.04 | 42.96 |
| Turns (ms) | 60 | 253.44 | 39.88 | 253.62 | 40.30 |

The energy span runs from 5% to 95% of cumulative squared amplitude. Attack measures time to 5% from note-on. Late decay runs from 95% to 99.5%. The middle measure compares the energy in the central quarter of the span with an even distribution. The centroid uses whole-event FFT power. The speed of the onset and brightness can differ even at similar durations.

Absolute levels differ between players. Velocity response uses the 127 strike of the same program and key as the anchor. Muting compares each damped stroke with its open counterpart at the same velocity. Spread is the population standard deviation of four repeats. The player measurements use 1 ms power bins, linear interpolation at energy crossings and the median of each group of four. No per-hit normalization is applied to level measurements.

## Translate the reference strokes

The pairings below compare playing gestures. The two steel profiles are useful analogues, with no evidence that the same instruments were recorded. Use Damping 90% for programs 1 and 3, 0% for 2 and 4. Programs 1–2 use Merengue Pro and 3–4 use Merengue Mid.

| Güira keys | Gesture | Surco notes | Speed and Length |
|---|---|---|---|
| 67 | Hit | 44 | 100%, 100% |
| 68–69 | Tip pair 1 | 45, 46 | 100%, 100% |
| 70–71 | Tip pair 2 | 45, 46 | 140%, 65% |
| 72–79 | Down and up, shortest to longest | 42, 43, 38, 39, 40, 41, 36, 37 | 100%, 100% |
| 80–82 | Short, medium and long swishes | 47 | 230% / 35%, 100% / 100%, 45% / 100% |
| 83–85 | Short, medium and long turns | 55, 48, 56 | 100%, 100% |

The güiro has seven groups of three notes starting at 60. The player did not label individual directions. In each of the first six groups, the first key produced two separated attacks. These use Cuban Gourd turn 48 at speeds 62, 78, 95, 108, 130 and 150%. Key 78 produced one attack, paired with 42 at 120%. The other two notes of each group use 42 and 43 at 75, 88, 100, 100, 105, 110 and 120%. The assignments compare envelope shapes. They cannot identify the recorded player's direction.

## Where the comparison falls short

Median span error improved for **90 of 97** program and key pairs at 45°. The seven that got worse were muted tips and swishes. The first muted güira's medium swish lasts about 90 ms versus 323 ms with the standard mapping. Damping a body changes its losses. It cannot tell the model how far the player moved the rake.

The following additional settings address these cases and the largest remaining error on a long downstroke. They were chosen after reviewing the results and are excluded from the scores above. Each duration is the median over the same five comparison velocities.

| Program / key | Surco note | Speed | Length | Reference | Adjusted |
|---|---:|---:|---:|---:|---:|
| 1 / 68 | 45 | 150% | 75% | 31 ms | 27 ms |
| 1 / 70 | 45 | 210% | 55% | 18 ms | 23 ms |
| 1 / 71 | 46 | 225% | 60% | 20 ms | 22 ms |
| 1 / 80 | 47 | 250% | 15% | 59 ms | 61 ms with CC24 and a 70 ms note |
| 1 / 81 | 47 | 245% | 30% | 90 ms | 94 ms |
| 1 / 82 | 47 | 68% | 100% | 472 ms | 470 ms |
| 3 / 68 | 45 | 175% | 65% | 27 ms | 25 ms |
| 3 / 78 | 36 | 135% | 100% | 695 ms | 692 ms |

## Other audio checked

I screened the audio tracks from all 20 local videos at 48 kHz. [The 12 profile fits](Measurements.md) use clean passages from 11 performances, with two different surfaces in the LP Multi demonstration. The exclusions below keep other instruments, narration and shaky source attribution out of the resonance fit.

| Excluded from fitting | Reason |
|---|---|
| [Calabazo](https://youtu.be/U3MggYnb_FI) and [lata](https://youtu.be/tGrsesfTto8) | Accompaniment under the scraper |
| [Güiro vs. güira](https://youtu.be/aOt4GYx7FAY), [reco-reco](https://youtu.be/XTJY01dfGgM) and [metal percussion](https://youtu.be/CMplZ2YHBpk) | Speech or other sounds prevent a confident isolated profile assignment |
| [Quijada groove](https://youtu.be/fYsHR3EyvRU), [quijada](https://youtu.be/PiDfVLyD1P8), [Vibra-Slap III](https://youtu.be/dhl4CB63BHs) and [vibraslap](https://youtu.be/DjA7iHgLT7U) | Different excitation mechanism |

I also decoded the [Salsa and Danzonete mixes](http://pulpoaudio.pulponet.de/?page_id=180) and the [tambora and güira demo](https://youtu.be/yL_LFpCiCyI). Their durations were 162.0, 128.7 and 33.7 seconds. Median shares of power below 1.2 kHz across active 20 ms windows were 94%, 85% and 99%. These are ensemble measurements. Only individual player outputs enter the gesture benchmark.

## Repeat the comparison

Run from a recursive checkout with C++20, Python and NumPy. The [reference table](StrokeMetrics.csv) contains only statistical summaries. Rebuilding the old engine uses the current test driver against four archived headers and the same pinned Common dependency. Each probe streams its audio to the analyzer. No reference player is required for scoring.

```sh
set -e
work=$(mktemp -d)
git archive c26d102 Source/Engine.hpp Source/Scrape.hpp Source/Controls.hpp Source/Profiles.hpp | tar -x -C "$work"
for version in old current
do
  headers=Source
  if [ "$version" = old ]; then headers="$work/Source"; fi
  c++ -O3 -std=c++20 -I"$headers" -ISource/vendor/pulso/common/include tools/strokes.cpp -o "$work/$version"
  python3 tools/benchmark.py --probe "$work/$version" "$work/$version.csv"
  python3 tools/benchmark.py --probe "$work/$version" --shallow "$work/$version-soft.csv"
done
python3 tools/score.py "$work/old.csv" "$work/current.csv" "$work/old-soft.csv" "$work/current-soft.csv" --per-note
```

For new captures, run the eight-bus Tentacle VST3 at 48 kHz, 512 samples per block, 120 BPM, default controls and no patterns. Use MIDI channel 1. Send each event from [cases()](../tools/benchmark.py) four times consecutively, placing note-on at the start and note-off after the given hold. Sum the buses and average left and right. Store mono little-endian float32 privately, without headers. Each güiro render is 57,600 samples with a full hold of 1,000 ms. Each güira render is 96,000 samples with a full hold of 1,800 ms. Use filenames `guiro.f32` and `metal1.f32` through `metal4.f32`. Run `python3 tools/benchmark.py --captures /private/captures /private/observations.csv`. The controls, stroke choices and feature calculations are explicit in [benchmark.py](../tools/benchmark.py).

To check repeat coverage, normalize each full-length waveform to unit energy. Within each velocity group, count distinct waveforms using zero-lag correlation of 0.9999 as the duplicate threshold. For each group after the first, compare each repeat to its closest match at the previous tested velocity. A median best correlation below 0.9999 indicates a different group. First observed velocities were 12, 36, 72 and 96 for güiro, and 12, 24, 48, 72, 96 and 108 for güira.

| Input | SHA-256 |
|---|---|
| Tentacle_8Bus.vst3 | `dfd04d385dd7692375228d466d42728ccd89d49099c15d4def8012e9d91d3f61` |
| DPinga_Guiro_PMO.bin | `0c848d7cbd6888e486a9e35b27df0fdfbba3323581e20a91de1d99baaac3dfca` |
| DPinga2_Guira.bin | `09c2f8f58c9a78f05dd8b1db7fec78472a15fc5ee1e8add5314548dfc007fd3b` |
