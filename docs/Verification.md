# Surco 1.0.0 verification

[Player guide](../README.md) · [Model](Model.md) · [Measured comparisons](Measurements.md) · [Build and native jobs](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/actions/runs/50416456804)

The instrument build uses product source `6ab5031`, Art `a02655e` and Common `3ed4905`. See [scripts/test.sh](../scripts/test.sh) for the compiled tests. The figures below describe one Linux x86-64 run.

| Check | Result |
|---|---|
| Physical engine | Rendered every combination of 12 profiles and 21 gestures into the three stereo stems. All were active, bounded and finite. Additional extreme settings covered 8–768 kHz, custom controller routing, controller resets, velocity response and invalid input. |
| Timing | Held loops matched across 113 and 2,048 frame blocks. The roll preserved its beat fraction during a 120 to 60 BPM change. Note-off and transport stop released the patterns. |
| VST3 interface | A small VST3 host compared the stereo and Multi bundles with the engine at 44.1, 48 and 96 kHz. Every pad started at the specified offset, with zero maximum sample difference in the tested blocks. The installed Linux bundles passed the same check. |
| Independent host | Both editors opened in Pedalboard. The stereo plug-in produced the same phrase at 113 and 1,024 frames per block. CC1 movement, damping, panic, pattern release and restoring a saved profile passed. A second session assigned CC16 to Pan, saved state, removed the route and restored it. The dry output moved right, centered and returned right. |
| Editor | Four portable canvas sizes, profile and tool selection, all computer keys, all pads, focus loss, picking, dragging, zoom piano scrolling, numeric input, controller reassignment, the variation switch and the articulation selector passed. Linux app input through an X11 display produced recorded audio from a drag, V and Q. With Room off, typing 100 for Pan moved the next stroke to the right channel. Space returned to silence. |
| Safety and speed | AddressSanitizer and UndefinedBehaviorSanitizer completed the engine and portable editor suites. The optimized profile sweep rendered 43.0 seconds of audio in about 0.46 seconds, excluding the display and host. |
| Packaging | The source archive rebuilt both Linux VST3s and the standalone without Git metadata. The tests passed again. The Windows cross-build and macOS universal standalone built on Linux. All three native platform jobs passed. Windows tested install, audio and uninstall. macOS verified both architectures, installed from the disk image into a custom location, loaded the bundles and tested the app. The downloaded Linux VST3s in a custom path with spaces also passed the bus comparison and the stereo host test. Both downloaded artifact archives matched the SHA-256 digests reported by GitHub. |

For the twelve profiles, the median absolute difference in spectral centroid was 1.0% relative to the held-out segments, with a maximum of 2.7% for Cuban Gourd. Median absolute error in ridge contrast was 1.05 dB. The largest contrast difference was Multi Ribs at 2.8 dB. These figures use the rounded [probe results](Measurements.md) and describe two features, without measuring perceived similarity.

The default phrase and profile comparison WAVs were byte-identical before and after moving to the shared piano and knobs. Chromium played the four-bar phrase and all twelve excerpts in the offline listening guide. The layout also fit narrow phone viewports.

Pedalboard logs a DPF assertion when it asks an active instance to activate again, plus component lifetime warnings during teardown. The audio assertions and state checks still passed. The native test host uses explicit activation, processing, deactivation and release. Timing results concern the rendered audio, without testing a physical MIDI keyboard, speakers, every commercial DAW or subjective indistinguishability from the references.

To check the synthetic comparison, start with the [four-bar MIDI phrase](../Demos/Surco.mid) and the default profile at 120 BPM. For the [dry comparison](../Demos/Profiles.wav), note how individual strokes separate on Wood Fish around 14 seconds and blur together on Reco Four at 18 seconds. The [measurement table](Measurements.md) gives the remaining differences from each recording.
