# Surco · Pulso güiros and scrapers

[HTML benchmark](benchmark/index.html) · [Sound measurements](benchmark/README.md) · [MIDI and profile mapping](benchmark/cases.json)

**Download Surco** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Surco/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Surco/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Surco/linux/)

**[▶ Play Surco in your browser](https://lambdawalker.github.io/physical-modeling.pulso.scrapers/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/releases/latest)

[Open the Surco guide](https://lambdawalker.github.io/physical-modeling.pulso.scrapers/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Drag a wooden stick along a Cuban gourd, reverse direction on a metal güira or rake the springs of a reco-reco. Surco synthesizes the impacts and friction as the tool moves. Each of the 18 profiles has a fitted resonance spectrum and a matched scraper. No samples or external player are needed.

[Hear the gourd](Demos/Surco.wav) · [Hear six before-and-after pairs](Demos/Articulations.wav) · [Hear six new güiros](Demos/Guiros.wav) · [Compare the original 12 profiles](Demos/Profiles.wav) · [Download the MIDI phrase](Demos/Surco.mid) · [Get a build](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/actions/workflows/release.yml)

![Surco with Cuban Gourd and its wooden scraper](Screenshots/Surco.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The two microphones share one setup across the instrument. It starts on Neutral, with distance at 24 cm and angle at zero.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

Click the small rectangle above a key to edit it without playing it. Scroll to reach any MIDI note from 0 to 127. The color at the tip matches the destination in the instrument selector. Play the key itself to audition the result.

**Edit on the 3D model.** Choose a gourd with **Surface** enabled. With the key editor open, the amber point marks the saved offset before MIDI movement. The teal area shows the variation shape, radii and angle from **Position**. Click or drag on the ridges to move the point without playing a note. Middle-drag to orbit, Shift + middle-drag to pan and scroll to zoom. If the point is hidden, rotate the model to bring it into view. Use **Copy** first to edit just this key.

![A custom execution projected onto the 3D instrument and its square position map](Screenshots/Execution.png)

**Studio** starts with the live controls. **Rock**, **Cha-cha**, **Salsa** and **Timba** each suggest a different fingering for C2–B2 (MIDI 36–47). They are editable maps. You supply the rhythm. Changing an assignment affects only the current layout.

Choose a stroke, its pressure and its speed. X places the stroke along the scraper. Y sets lateral placement on instruments that support Surface mode. Try **Cha-cha** on C2 and D2 for long down and up strokes, then G2 for a short stroke.

- Select a destination or execution with the arrows to assign it, or click **Assign** to accept the displayed pair. **Silence** disables a key. **Default** restores that layout's original behavior for the key.
- Slots 01–08 start with factory executions. Edits affect every key using that execution, even in another layout. **Copy** assigns a free slot from 09–16 to the selected key for independent editing. **Rename** accepts up to 12 printable ASCII characters. Press Enter to save. Click **Reset** twice to restore the shared execution.
- On **Position**, drag the point or set each coordinate from 0 to 127. Choose an ellipse or rectangle, adjust the two radii independently and rotate the area. Zero fixes an axis before rotation. Both radii at zero disable position variation. Each note adds the channel's signed movement to the offset, then samples within both the area and the playable bounds.

### MIDI input for assigned keys

| Mode | X | Y |
| --- | --- | --- |
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

Select the mode on **MIDI input**. It applies to every layout in the instance. CC121 resets movement on that channel. The host saves the maps and profiles with the project. Standalone saves the layout and execution bank in execution-v1.txt under the app preferences on exit.

## Playing controls

Use Gesture, X, Speed and Pressure to the left of the piano. X controls the center of the stroke. In Surface mode Y takes the place of Speed. Click the gesture name to audition. Humanize retains the coupled path, timing and force differences of earlier presets. Set it to zero to hear individual rings in isolation.

Drag the amber center up or down to change a value. Drag the teal outer ring to change its variation, or click either number to type. At 0% the ring is off. A depth of 25% on a 0–100 control allows 60 to range from 35 to 85. The engine picks a new value for each strike or movement and leaves the knob at its base setting.

### Surface point

On a supported profile, choose Surface and drag the amber point beside the piano. Click X or Y to type a coordinate. The arrow opens a larger view with separate sliders for X and Y variation. Click either teal percentage to type it or its badge to assign a controller. Right-click the pad to center it. Right-click a slider to reset that axis.

Choose the ellipse for a rounded area or the rectangle for independent X and Y movement. The teal area stays within the current surface. Set one slider to zero to move along a line, or both to zero to repeat the same target. Set Humanize to zero to isolate the target from the scrape’s natural path variation.

![Expanded XY control with a 25% horizontal and 35% vertical radius](Screenshots/SurfacePoint.png)

## Play a first phrase

Start with **Cuban** and play **Q** on beat one, **R** on beat two and **E** on the following offbeat. Repeat over beats three and four, or hold **Z**. Change to **Merengue** and hold **V**. Turn up Damping to hear the shell recede. For a different attack, change Matched to Wire brush.

- Drag the ridges to play at your own speed. Reverse mid-stroke, or pause and let the sound die away. Tap either rim for a knock. Right-drag to orbit and use the wheel to zoom.
- Switch off Motion for a still model. Switch off 3D for a [flat playable strip](Screenshots/Strip.png). Drag the piano horizontally to scroll. Drag knobs vertically and right-click a knob to restore its default. Click a value to type, Enter to commit or Escape to cancel. Set a ring to 0% to turn it off.
- The six shortcuts at the top select bodies. The [instrument menu](Screenshots/Profiles.png) has all 18. Selecting a body keeps your other settings. Matched picks a tool for the new body.
- **Space** or MIDI **35** silences both the scrape and the room. Only one tool moves at a time. A new gesture takes over, and the shell continues to vibrate between strokes.

## Play across the ridges

![Guicharo in Surface mode, with three loaded rake tips and the path of the last scrape](Screenshots/Surface.png)

**Classic** opens with the original sound. Choose **Cuban** or **Boricua** and switch to **Surface** above the model. Set Humanize and the variation rings to zero for a repeatable path. Drag across the ribs for the rhythm and move toward either shoulder for a change in the ringing tone. Try a return stroke along the middle. You can also steer a keyboard stroke or a running groove.

On **Guicharo** (Boricua), hold **Z** and turn **Wrist lean** slowly from the center to either extreme. The matched rake goes from five loaded tips to three. Watch the teal tips and listen for the gaps between clicks. A single stick has no lean control. The other ten instruments keep Classic behavior, even if Surface is selected when changing profile.

| Action | Factory MIDI | While playing |
|---|---|---|
| Travel along X | CC1 | Place the tip silently, then move between the mouth and tail. The change in X determines speed and direction. |
| Placement Y | CC25 | 0 is the lower shoulder, 64 is center and 127 is the upper shoulder in the front view. Moving Y alone makes no new clicks. |
| Wrist lean | CC26 | 64 keeps the rake level. Roll either way to unload one side. Angle still controls forward tilt. |
| Pressure and damping | CC20 and CC22 | Change force or shorten the ringing tail during a pass. |

The white dot shows the performed setting. The knob and number retain the panel value during a MIDI override. The path follows the playing tool. Turn Motion off for a still view or switch 3D off for the [flat strip](Screenshots/SurfaceStrip.png). In a host, select Playing mode = Surface, then send the CCs or hold note 60 and automate Scrape position, Placement Y and Wrist lean. Lift with note-off on 60. CC121 releases direct CC1 control and resets controller overrides.

[Hear the two pairs](Demos/Surface.wav) · [Play the two-bar MIDI phrase](Demos/Surface.mid) · [Measurements and listening test](docs/Surface.md)

Use the factory map at 120 BPM for the phrase. Play it once on Cuban Gourd and again on Guicharo. After a centered pass and return, the tool travels toward both shoulders, leans in each direction and finishes level. The file resets controller overrides at the end.

## Keyboard and MIDI

| Computer keys | MIDI notes | Gestures in order |
|---|---|---|
| Q W | 36–37 | Long down and up |
| E R | 38–39 | Short down and up |
| T Y | 40–41 | Medium down and up |
| U I | 42–43 | Very short cuts down and up |
| A S D | 44–46 | Knock, tip down, tip up |
| F G H J K | 47–51 | Swish, turn, flutter, muted, held roll |
| O P L N M | 52–56 | Brush down, brush up, swell, flip, long turn |
| Z X C V B | 30–34 | Hold for salsa, cha cha, bolero, merengue or cumbia |
| Drag | 60 | Hold this note and automate Scrape position |
| | 73–74 | General MIDI short and long güiro |

One-shots complete after note-off by default. Send **CC24 at 64–127** on the playing channel before a note to lift the tool when you release that note. Send 0–63 to return to one-shots, or CC121 to clear the switch on all channels. An explicit CC24 assignment overrides the switch. The on-screen buttons still trigger complete strokes.

Release a loop key to finish the current stroke. Roll rate sets the subdivision of K. The five grooves are original one-bar phrases in 4/4. They start on the incoming note and follow tempo changes. Auto uses host BPM or 120 BPM in the app. Turn Tempo up to override it.

**CC1** moves the scraper directly. The first value places it silently. Subsequent changes play along the surface. **CC20** controls pressure, **CC21** speed, **CC22** damping and **CC23** length. Pressure and damping move during a stroke. Speed and length set the next stroke. Move the corresponding control to resume automation, or send CC121 to reset controller overrides. CC120 and CC123 stop all sound.

Click a CC badge and enter a number from 0 to 119. An explicit assignment takes priority over the factory mapping, including CC1. Click the badge and press Delete to restore the original routing. DAW sessions retain the assignments. The arrows beside the instrument step through profiles by name. The articulation arrows select a gesture to audition by clicking its name.

## Play the revised strokes

- On **Cuban Gourd**, play **G** or **M** and listen for the stick to ease off as the hand reverses. Try Speed at 62% and 150% to hear the gap change.
- On **Merengue Pro**, play **U I** softly, then **Q W**. The comb keeps rubbing under a light touch. Try **S D** for tips, **F** for a swish or **N G M** for three lengths of turn.
- The default **45°** angle keeps the bright sound of the video performances. For a softer steel sound with the Matched rake, try **27°** on Merengue Pro and **22°** on Merengue Mid. Raise Damping to **90%** to hear the body recede.

The [articulation comparison](docs/Articulations.md) covers the A/B clips, MIDI settings, velocity sweep, reference measurements and remaining differences.

## Listen across materials

Click the instrument name to try **Guiro Claro**, **Liso**, **Vivo**, **Sol**, **Seda** or **Metal**. Play MIDI 36 softly and then firmly. Listen for the individual clicks of Claro’s wooden stick and the longer wash of Metal’s seven tines. The six voices share the existing keyboard layout and editable strokes.

[Guiros.wav](Demos/Guiros.wav) plays the same three-second phrase through each voice with a shared gain. In a DAW, automate **Guiro voice** to select one of them. Set it to **0 · Use Profile** to hear the existing **Profile** automation again. [See the measurements and model choices](docs/Guiros.md).

| Start | Guiro voice | Start | Guiro voice | Start | Guiro voice |
|---:|---|---:|---|---:|---|
| 0 s | 1 · Claro | 6 s | 3 · Vivo | 12 s | 5 · Seda |
| 3 s | 2 · Liso | 9 s | 4 · Sol | 15 s | 6 · Metal |

To compare profiles without a DAW, run `uv run Demos/listen.py` from the repository root. Open `Downloads/Surco-Listening-Guide.html` in a browser. The 31 clips include all 18 bodies, six before-and-after pairs and a four-bar demo. Press a waveform to listen or Escape to stop.

![Steel güira and multi-tine scraper](Screenshots/Merengue.png)

[Profiles.wav](Demos/Profiles.wav) plays the same two-second phrase through the twelve original profiles with room and gesture variation off. Each entry starts at the indicated second.

| Start | Profile | Start | Profile | Start | Profile |
|---:|---|---:|---|---:|---|
| 0 | Cuban Gourd | 8 | Multi Fine | 16 | Reco Three |
| 2 | [Guicharo](Screenshots/Boricua.png) | 10 | [Super Resin](Screenshots/Resin.png) | 18 | [Reco Four](Screenshots/Reco.png) |
| 4 | Merengue Pro | 12 | Turbo Resin | 20 | Guacharaca |
| 6 | Merengue Mid | 14 | [Wood Fish](Screenshots/Fish.png) | 22 | Multi Ribs |

## Install

Starting with **1.3.0**, each release has its own VST3 ID and filename. After a rescan, select **Surco 1.3.0** or **Surco Multi 1.3.0** in your DAW. Keep the previous pair during setup so projects can reopen the plug-ins they used. Choose removal only if you no longer need that pair. Older releases share the original IDs, so keep one unversioned pair for those projects. The standalone app updates in place.

See [all Surco releases](https://github.com/lambdawalker/physical-modeling.pulso.scrapers/releases) for older versions and portable packages. The release includes `SHA256SUMS` for package verification.

Choose the Debian package or Linux VST3 ZIP, the Windows x64 setup program or the universal Mac disk image. The installers let you choose your VST3 folder. The Mac binaries use ad hoc signing.

On Linux, extract the two bundles from the VST3 ZIP into `~/.vst3` or use the Debian package. Extract the portable tarball as a unit and run `Surco/Surco`. In your DAW, load **Surco** on an instrument track for stereo. **Surco Multi** uses three stereo buses in By instrument mode. Route Body 1–2, Scraper 3–4 and Room 5–6 to the mixer to hear the full instrument.

## Build and verify

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Clone recursively. The [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) libraries are pinned in the repository. On Linux use a C++20 compiler, GNU Make, pkg-config, Cairo, X11 and SDL2 development packages.

```sh
git submodule update --init --recursive
make -C Source -j2 vst3
make -C Source -j2 MULTI=1 vst3
Source/standalone/build.sh linux
scripts/test.sh
uv run scripts/check-vst3.py bin
```

The [workflow](.github/workflows/release.yml) runs the full packaging build. The optional host test uses uv to load NumPy, mido and Pedalboard. Run `uv run Source/tests/host.py bin/Surco-1.3.0.vst3 --demo` to render the gourd and `uv run Demos/compare.py bin/Surco-1.3.0.vst3` for all profiles.

[Physical model and references](docs/Model.md) · [Reference measurements](docs/Measurements.md) · [Verification](docs/Verification.md) · [MIT license](LICENSE)

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Surco 1.2.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Place the tool.** Choose Surface on Cuban Gourd. CC1 first places the tip, then moves it. Compare Y settings of 64 and 96 on CC25 over the same travel.
- **Lean the rake.** On Guicharo, move CC26 from 64 to 127. Listen as pressure shifts from five loaded tips to three. The stick on the gourd has no rake to tilt.
- **Separate body and friction.** Use By instrument and solo pair 2. Change Pressure with CC20, then listen to the tail on pair 1. Player styles keep your direction and use one tool.

The single scraper follows its authored direction. Humanize can vary the center, pressure and tool angle of a triggered pass. There is no Two hands, Alternate, Sympathetic, Persistence or damper pad. Use grip, lift and damping to control contact and decay.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR level**.

### Surco Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | The body uses pair 1 and scraper friction uses pair 2. The microphone settings are shared. Room uses pair 3. |
| By mic | A stays on the original part pairs. B uses pairs 4–5 in the same order. Room stays on 3. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 5 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Physical model](docs/Model.md) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)

## CLAP and browser builds

The shared build produces stereo and Multi CLAP alongside VST3 (`make -C Source clap-versioned` and `make -C Source MULTI=1 clap-versioned`). Installers include CLAP in the platform standard location; separate CLAP ZIPs are also produced.

For the browser build, activate Emscripten 4.0.22 and run `scripts/web.sh --sdk /path/to/webaudiomodules-sdk`. Serve `dist/web/Surco` over HTTPS or localhost, then open `index.html`. Compatible WAM 2 hosts load `index.js`. Choose Native UI for the full portable editor, or HTML + WebGL (preview) for responsive concentric HTML knobs (amber value / teal variation) and GPU-rendered Art models. Both views use the same AudioWorklet and retain sound settings when switching. Direct links accept `?view=native` and `?view=html`. Hardware MIDI, WAV import and shared JSON presets are available; native profile pickers, pattern editing and browser-local kits remain in Native UI. The earlier plain HTML editor remains at `wam.html`; WAM hosts still use its accessible controls. See [web build details](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Web.md).

After the Pages workflow deploys this revision, [play Surco in your browser](https://lambdawalker.github.io/physical-modeling.pulso.scrapers/play/).

The HTML editor follows the native concentric-knob and piano design, with separate CC assignments and a visible Web MIDI input selector. Hover the piano or 3D scene to use computer-keyboard shortcuts. In both the VST and web editors, hold Shift when starting a drag on the inner knob to adjust its outer variation ring.
