# Playing the width of the güiro

[Play Surco](../README.md#play-across-the-ridges) · [Dry pairs](../Demos/Surface.wav) · [MIDI phrase](../Demos/Surface.mid) · [Checks](Verification.md)

## Listen first

The four clips use the same 400 ms stroke and matched RMS level. On the gourd, listen to the ringing tone under the stick. On Guicharo listen for the spacing within each group of clicks.

| Start | Body and matched tool | Placement CC25 | Lean CC26 | Centroid | Ridge contrast |
|---|---|---:|---:|---:|---:|
| 0.00 s | Cuban Gourd, center | 64 | 64 | 4246 Hz | 12.06 dB |
| 0.75 s | Cuban Gourd, upper shoulder | 96 | 64 | 4221 Hz | 12.57 dB |
| 1.50 s | Guicharo, level rake | 64 | 64 | 7560 Hz | 5.94 dB |
| 2.25 s | Guicharo, three loaded tips | 64 | 127 | 7514 Hz | 9.09 dB |

To run the blind test, execute `python3 Demos/surface.py` from the repository root with a C++20 compiler, Python and NumPy. Open `Downloads/Surface/Surco-Listening-Test.html` in a browser. The page embeds the four synthesized clips. Play both choices, then identify a random repeat. Ten correct choices in twelve trials per pair is a proposed listening target. Repeat the gesture in a phrase to judge its musical value. No listener scores have been collected.

## What drives the sound

- **X** runs the length of the ridged band. The first CC1 starts silent manual contact. Travel, reversal and the per-tip offsets follow the same ridge map as Classic. A stopped X adds no impacts. A lift or reversal leaves energy in the existing resonators.
- **Y** follows the local curvature from −1.03 to +1.03 radians around the front. The tip center has room for a rake on either side. Four estimated angular mode shapes weight incoming shell impulses at the contact point. Frequencies and ringing state stay fixed. Moving a single tip sideways leaves the dry Scraper stream sample-identical. The rim knock keeps its own response.
- **Wrist lean** is roll about the travel axis. Each tine has a normalized offset from −1 to +1 across the rake. At signed lean L and offset t, relative lift is `abs(L) - t * L`. A smooth compression curve unloads tips between 0.2 and 1.5. The same total load is shared across seated tips with a threefold cap. The effective contact width, `sum(load)^2 / (tip count * sum(load^2))`, scales sliding friction. Each tine still advances its ridge cursor and consumes the same noise sequence while lifted.
- **Replay** uses fixed storage for up to ten tines. The audio thread smooths the two new controls and reports them separately from panel targets. The editor samples up to 24 points of the performed path. It picks the visible body triangles under the tool and rejects the smooth back. Disable Motion to stop the animation without altering audio.

Host parameters 0–36 retain their meanings. New parameters 37–42 are Playing mode, Placement Y, Wrist lean, Surface motion (read-only) and the two CC assignments. Saved assignments take priority. CC24 retains its per-channel release behavior. CC121 clears overrides. The single moving tool follows controls across channels. A change to another body clears resonance as in Classic. The new mode currently applies to Gourd and Slim only. The steel güira has a wraparound texture, so the shoulder of the gourd would be a poor boundary for its rake.

## Reproduce the comparison

The [probe](../tools/surface.cpp) resets the engine and seed per take at 48 kHz. Angle is 45°, pressure CC20 is 64, Ridges is 100%, output is −12 dB, and damping, room and variation are off. After 100 ms of settling, CC1 runs from 12 to 112 in increments of one every 4 ms. The tool stays still for 250 ms. The [script](../Demos/surface.py) writes the original levels to `Downloads/Surface/stems.npy` in clip, frame, Body/Scraper order. It calculates [median active-frame centroid and contrast](Measurements.md) before level matching. The four summed stems agreed with a separate Linux stereo VST3 render to within 0.00000001 per sample.

The script checks 45 Classic combinations of Angle (5° to 85° by 10°) and pressure (CC20 at 16, 40, 64, 88 and 112). After RMS matching, the closest waveform to the off-center stick used 45° and 112, with relative RMS error 0.392. For the leaning rake it used 45° and 64, with error 0.420. These distances measure waveform differences. They cannot establish whether listeners distinguish them.

## Reference recordings and limits

[PulpoAudio’s D’Pinga Guiro](https://www.kvraudio.com/product/dpinga-guiro-by-pulpoaudio) covers three sounds at seven speeds. Its Danzón example places the güiro in an ensemble. The [developer’s demo post](https://www.hispasonic.com/foros/dpinga-nuevos-plugins-percusion-para-salsa/512863) links a Latin jazz mix. The [separate D’Pinga2 Güira](https://www.hispasonic.com/foros/nuevos-instrumentos-dpinga-tambora-guira-cajon-pulpoaudio/533903) is another useful comparison for steel. The plugin and its sample banks were not used to generate or fit these clips.

The existing [reference table](Measurements.md) measures Latin Percussion’s [Cuban Style Guiro LP249](https://www.youtube.com/watch?v=uJI4SbEFuOY) and [Guicharo LP245](https://www.youtube.com/watch?v=cVpAtBQBZBg). The held-out passages have median contrasts of 12.5 and 5.8 dB respectively. The neutral passes above provide a check against those values. The recordings contain different gestures and do not label lateral position, equal force or individual tine contact. The angular response, tine count and unloading curve remain modeling choices. A controlled recording of the same stroke at two positions and two wrist angles would test them directly.
