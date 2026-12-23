# Making a güiro playable

[Player guide](../README.md) · [Measurements](Measurements.md) · [Audio engine](../Source/Engine.hpp) · [Contact model](../Source/Scrape.hpp)

## Listen for the tool crossing the surface

With Room and Variation at zero, compare Q and E on the Cuban gourd. Slowing Q stretches the intervals between teeth. Raising Ridges packs more impacts into the same distance. Reversing the direction changes the attack, the way the teeth line up with the scraper and the order in which they sound. For a dry comparison, turn Scraper all the way down and listen to Body alone. Then swap the two levels.

The central gesture is a single tool moving along a ridged body. The stereo plug-in sums two dry components and a stereo room. [Surco Multi](../README.md#surco-multi-routing) starts with One mix. By instrument separates body, scraper and Room on pairs 1–3. By mic adds B for body and scraper on pairs 4 and 5. Each has the same master gain and a soft output limit. Very loud signals can engage the limit at different points when stems are mixed externally.

## Optional Surface mode

[Surface contact](Surface.md) extends the Classic pass on Cuban Gourd, Guicharo and the five new gourd models. The [contact calculation](../Source/Contact.hpp) redistributes pressure across the rake. The [scraper](../Source/Scrape.hpp) weights each crossing and applies lateral position to incoming body excitation. The new readback carries performed placement and lean. The [shared mesh](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/6fe077c4964cbf11a473f9e246379f0f270fd7a7/include/pulso/art/scrapers.hpp) projects the path onto the curved instrument.

## References and assumptions

The [PulpoAudio güiro](http://pulpoaudio.pulponet.de/?page_id=180) and [güira](http://pulpoaudio.pulponet.de/?page_id=184) informed the initial stroke choices. A second pass measured the audio from both instruments in Tentacle. See the [articulation benchmark](Articulations.md) for the velocities, note lengths, comparisons and limits. The [güira manual](http://pulpoaudio.pulponet.de/wp-content/uploads/2021/11/DPinga2_Guira_Manual.pdf) identifies two instruments played open and muted. Surco keeps its own MIDI map, generated grooves, continuous velocity response and the resonance weights fitted to the videos. No PulpoAudio instrument banks, pattern files or sound recordings ship with Surco.

Latin Percussion describes a natural gourd in its [Cuban Style](https://www.lpmusic.com/products/lp249-cuban-style-guiro/) and molded grooves in the [Super Guiro](https://www.lpmusic.com/products/lp243-super-guiro/). The [Pro Merengue](https://www.lpmusic.com/products/lp304-pro-merengue-guira-w-scraper/) is open stainless steel, 13 inches long by 5½ inches in diameter. These informed the materials and approximate proportions of the drawings. [Multi Guiro](https://www.lpmusic.com/products/lp452-multi-guiro/) has two different surfaces and a shaker fill. Its demonstration changes surfaces and then switches to shaking. Multi Fine uses seconds 1–12 and Multi Ribs uses seconds 15–26. The final shaking passage is excluded.

The [six additional güiros](Guiros.md) use a separate set of velocity-dependent fits. The 11 video performances give the original 12 spectral fits. The recording chain, room and playing technique influence each fit. Comparison windows come from later parts of the same recordings, so they test consistency within a performance. Absolute SPL, exact ridge counts, tine counts, dimensions and contact forces cannot be determined from these clips alone. Counts, track length, pressure, roughness and damping are effective model choices. The color patterns and geometry are original illustrations. Related jawbones and vibraslaps use a different excitation mechanism and are outside this family.

## Excitation and motion

1. The [path table](../Source/Scrape.hpp) gives normalized travel, duration, force, direction and passes. A cubic trajectory rounds the speed profile. Speed, length, center, velocity and variation shape each new stroke. Near either end, the path shifts to stay on the usable surface. Length saturates at the full surface. A knock makes one impulse with no travel. On the Cuban gourd the hand lightens near a reversal, then leans back into the ridges. Steel turns maintain more contact. A tempo-synced phrase caps the duration of each free stroke at its allotted beat fraction.
2. The profile defines a deterministic ordered set of teeth. Each tine has a small longitudinal offset. The moving tool visits every crossed ridge in either direction. Velocity and pressure weight the initial impulse, individual contacts and inter-ridge friction. The texture is a sum of damped packets and continuous sliding noise. At rest the excitation stops. A gesture random generator is separate from the contact noise. Zero variation fixes gesture geometry while microscopic noise remains. The steel model splits impact energy between immediate friction and a longer decay representing flexible tines. Damping accelerates the loss in the second component. A gated note release ramps down force over 4 ms on steel and 28 ms elsewhere, leaving the resonators free to decay.
3. Each profile has 24 modal weights. Two banks of damped resonators separate shell vibration from higher-band rubbing noise. The spring profiles narrow shell bandwidth. Damping shortens and quiets the body, also reducing friction output. Pitch shifts the shell more than the tool. Angle tilts the excitation spectrum. Below 45° a multi-tine scraper on steel spreads force over a wider area. A smooth frequency-dependent weight reduces its coupling to higher modes. The 6 kHz scale and degree settings are model choices. The videos do not specify an actual contact angle. Center changes the location-dependent mode weights as well as contact timing. Changing the body clears the old resonator state.
4. Manual contact starts silently at the indicated position. A bounded slew follows the controller or drag. A stopped tool can leave a decaying tail but cannot excite new ridges. Two read-only feedback parameters report stroke identity, pad, position and contact to the editor. Audio never waits for a redraw.
5. The five looping phrases have sixteen steps per bar and start on note-on. Each onset limits its stroke to the space until the next one. A tempo change rescales time remaining until the next event. Releasing the matching MIDI channel and note stops further onsets. Transport stop also releases active loops. The panic note clears the room buffer immediately.

The C++ engine uses fixed-size storage and Pulso Common for MIDI ordering, resonators, room and stereo pairs. At 100% pitch ratio the highest center is 17.4 kHz. Modes taper out before Nyquist. The editor uses the [shared Art geometry](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/a02655e/include/pulso/art/scrapers.hpp) with an editor-local CPU depth buffer.

## Reproduce the measurements

Use a private reference directory with files whose names contain the bracketed IDs from [the table](Measurements.md). The following builds the dry probe and prints comparisons without changing the product. Install uv and put FFmpeg on PATH. Use `--write` to regenerate the profile header and table after reviewing the chosen segments.

```sh
work=$(mktemp -d)
c++ -std=c++20 -O3 -ISource -ISource/vendor/pulso/common/include tools/probe.cpp -o "$work/probe"
(cd "$work" && ./probe)
uv run tools/measure.py /path/to/private/audio --renders "$work"
```

Each active 20 ms window contributes a normalized power spectrum. The fitter approximates the mean with nonnegative powers of damped sinusoidal responses, then stores their square roots. The synthetic comparison cycles over four travel lengths in both directions. The measurements describe spectral balance and contrast between impacts. They cannot establish perceptual equivalence to a particular instrument or player.
