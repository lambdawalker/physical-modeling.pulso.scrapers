# Surco 1.0.0 verification

[Player guide](../README.md) · [Model](Model.md) · [Measured comparisons](Measurements.md) · [Build and native jobs](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/actions/runs/50423853492)

## Surface preview

See the [controlled pairs and test method](Surface.md). A local Linux comparison against [d8f379a](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/commit/d8f379aac7c8ddbe07952c9114f6209929e202f3) matched six channels of Classic audio byte for byte across all 12 profiles at 44.1, 48 and 96 kHz. A separate native host restored saved sessions from the prior stereo processor on both supported profiles. It saved and reloaded new Surface settings and reproduced the same samples with buffers of 113 and 512 frames.

The processor tests compare stereo and all three Multi pairs against the engine with both new controls active. Maximum sample error was zero. Engine tests cover neutral contact, single-tip lean, moving Y while stationary, reversal, reset, controller reassignment and panic. The same timestamped score reproduced identical audio at block sizes 1, 32, 128, 512 and 4096. The portable UI tests exercise picking through the moving tool, orbit, zoom, both views and fallback. The standalone passed its dummy audio and video test. Listening results are still open.

## Articulation update

The [new run](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/actions/runs/50423853492) built `0469b19` with the same Art and Common revisions as the first build. Linux, Windows and macOS all passed. Both downloaded artifact ZIPs matched the SHA-256 digests supplied by GitHub. The run was a branch build. Release publication is reserved for tags.

- [Reference comparison](Articulations.md) covers 5,432 performances, the matching recipes and all timing exceptions. Two independent executions of the model probe with the same settings produced identical tables. Repeating the baseline with CC24 sent to the previous build gave the same measurements as leaving it out.
- The Linux engine passed the gourd return, quiet steel, damping, tool, gate, channel and override tests alongside all prior engine and portable editor tests. AddressSanitizer and UndefinedBehaviorSanitizer passed. The optimized 43-second profile sweep took 0.50 seconds on this machine.
- Both installed Linux VST3s and the downloaded Linux bundles in a custom path matched the engine with zero maximum sample difference in the bus tests. The installed and downloaded standalone apps passed their headless tests. Pedalboard verified key release, panic, timing and recall on the stereo build. Its existing DPF lifecycle warnings remain.
- Chromium played all 25 clips in the updated offline guide, including the six A/B pairs. Switching clips and Escape stopped playback. The page fit widths of 375, 420, 720 and 860 pixels.
- The dry probe now allows 1.5 seconds per gesture to include the tails of the slower steel strokes. With this same interval in both builds, median absolute [video centroid](Measurements.md) error went from 1.01% to 1.11%. The largest new error was 4.70% for Cuban Gourd. Median absolute ridge contrast error went from 1.10 to 0.65 dB. These scores compare with later passages of the same performances.

## Original build

The original instrument build uses product source `6ab5031`, Art `a02655e` and Common `3ed4905`. See [scripts/test.sh](../scripts/test.sh) for the compiled tests. The figures below describe one Linux x86-64 run.

| Check | Result |
|---|---|
| Physical engine | Rendered every combination of 12 profiles and 21 gestures into the three stereo stems. All were active, bounded and finite. Additional extreme settings covered 8–768 kHz, custom controller routing, controller resets, velocity response and invalid input. |
| Timing | Held loops matched across 113 and 2,048 frame blocks. The roll preserved its beat fraction during a 120 to 60 BPM change. Note-off and transport stop released the patterns. |
| VST3 interface | A small VST3 host compared the stereo and Multi bundles with the engine at 44.1, 48 and 96 kHz. Every pad started at the specified offset, with zero maximum sample difference in the tested blocks. The installed Linux bundles passed the same check. |
| Independent host | Both editors opened in Pedalboard. The stereo plug-in produced the same phrase at 113 and 1,024 frames per block. CC1 movement, damping, panic, pattern release and restoring a saved profile passed. A second session assigned CC16 to Pan, saved state, removed the route and restored it. The dry output moved right, centered and returned right. |
| Editor | Four portable canvas sizes, profile and tool selection, all computer keys, all pads, focus loss, picking, dragging, zoom piano scrolling, numeric input, controller reassignment, the variation switch and the articulation selector passed. Linux app input through an X11 display produced recorded audio from a drag, V and Q. With Room off, typing 100 for Pan moved the next stroke to the right channel. Space returned to silence. |
| Safety and speed | AddressSanitizer and UndefinedBehaviorSanitizer completed the engine and portable editor suites. The optimized profile sweep rendered 43.0 seconds of audio in about 0.46 seconds, excluding the display and host. |
| Packaging | The source archive rebuilt both Linux VST3s and the standalone without Git metadata. The tests passed again. The Windows cross-build and macOS universal standalone built on Linux. All three native platform jobs passed. Windows tested install, audio and uninstall. macOS verified both architectures, installed from the disk image into a custom location, loaded the bundles and tested the app. The downloaded Linux VST3s in a custom path with spaces also passed the bus comparison and the stereo host test. Both downloaded artifact archives matched the SHA-256 digests reported by GitHub. |

For the twelve profiles, the median absolute difference in spectral centroid was 1.0% relative to the held-out segments, with a maximum of 2.7% for Cuban Gourd. Median absolute error in ridge contrast was 1.05 dB. The largest contrast difference was Multi Ribs at 2.8 dB. These figures use the rounded [original probe results](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/blob/c26d102/docs/Measurements.md) and describe two features, without measuring perceived similarity.

The default phrase and profile comparison WAVs were byte-identical before and after moving to the shared piano and knobs. Chromium played the four-bar phrase and all twelve excerpts in the offline listening guide. The layout also fit narrow phone viewports.

Pedalboard logs a DPF assertion when it asks an active instance to activate again, plus component lifetime warnings during teardown. The audio assertions and state checks still passed. The native test host uses explicit activation, processing, deactivation and release. Timing results concern the rendered audio, without testing a physical MIDI keyboard, speakers, every commercial DAW or subjective indistinguishability from the references.

To check the synthetic comparison, start with the [four-bar MIDI phrase](../Demos/Surco.mid) and the default profile at 120 BPM. For the [dry comparison](../Demos/Profiles.wav), note how individual strokes separate on Wood Fish around 14 seconds and blur together on Reco Four at 18 seconds. The [measurement table](Measurements.md) gives the remaining differences from each recording.
