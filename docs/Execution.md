# Physical execution profiles

Surco has one moving scraper and two recorded components (body and scraper).
The two output buses are not two instruments. Every playable stroke key now
resolves a physical recipe before reaching the contact solver. No technique
name, gesture number, or preset switch reaches `Scrape`.

| Owner | Controls |
| --- | --- |
| Shared construction | Body profile/material, ridge density, pitch, scraper type and tine geometry |
| Per-key execution | Along/across placement and variation area; MIDI/fixed velocity and variation; signed travel, duration and variation, pass count, acceleration rounding; pressure and variation; scraper angle/lean; normal approach velocity; holding-hand damping and variation; loading/unloading time, remaining load, hold time; note-off release; held repeat and period |
| Recording | Body/scraper bus levels, pan, output; Common microphones, room, EQ/dynamics and output routing |
| Transport/view | Groove tempo, manual surface drag, Classic/Surface visualization, camera and motion display |

Positive/negative travel selects direction. Passes reverse the same trajectory
without clearing the resonators. Duration determines speed; rounding determines
acceleration. Pressure is sampled from the same loading/unloading envelope that
the editor plots. A zero-length recipe with normal approach velocity produces a
knock. Low load, long loading time, repeated passes and holding-hand pressure
produce familiar swishes, swells, turns, flutter and muted strokes through the
same equations. The chosen material still determines modal weights, friction,
tine compliance and contact geometry.

## Editing and state

Ctrl-click or hold a piano key to open the grouped editor. Choose a keyboard
layout, reusable execution profile and velocity source. Amber controls edit the
value; teal rings edit its variation independently. The affected-assignment list
shows all keys/layouts sharing a profile. Save shared profile updates those
assignments. Copy for key allocates a named user profile and reassigns only that
key. There are 21 stroke recipes, 16 imported legacy-profile slots and 11 user
slots; the five factory layouts can be copied into eight named user layouts.

Edits live in a native C++ draft. Native and HTML use the same draft, validation,
save plan, field descriptors and sampled trajectory/pressure graphs. Audition
sends a snapshot through a bounded audio queue and changes no parameters or
assignments. Cancel discards the draft. Names/capacity are validated before a
single host write occurs. Right-click the instrument auditions a local copy at
that position. In the 3D profile editor, a click places and auditions the current
draft, a drag adjusts its placement, and a right-click auditions the unchanged
draft. Middle-drag orbit, pan and zoom remain available. The saved key changes
only on Save.

The hitting surface is S1, the ridged strip. Its along/across chart is a rectangle,
including curved gourd and cylinder constructions whose playable strip is shown
unwrapped. The physical-surface outline toggle changes only the map display;
it is separate from the ellipse/rectangle variation distribution.

The main view has a temporary audition preview initialized from the selected
key. Place the point, Shift-drag its variation, or enter variation, rotation and
velocity values. The preview button and right-click map audition that local
snapshot. These controls never write saved profiles, assignments or retired
global parameters. Selecting another key or updating its saved profile reloads
the preview. Native and HTML share this local state and the same surface chart.
Dragging the main 3D body continues to play the physical scraper directly.

The HTML view uses Common's responsive instrument shell, profile editor, Studio,
microphone/FX panels, Library and MIDI tools. Surco's small groove adapter exposes
the same five native phrase keys. Library offers the six native construction
presets; recording A/B, save/recall, microphone placement and graphs remain in
the shared recording panels. Camera position and stage folding persist in the
browser. Keyboard performance remains available in both renderers. Native
slot metadata identifies the single scraper by its current construction preset;
Body and Scraper recording buses do not create additional instrument slots.
The browser motion toggle reflects the native scene state. Native
microphone-pattern overlays use premultiplied alpha through antialiasing, keeping
the polar lobe translucent on the scene background and over the instrument.
Rendered capsules use the DSP's body envelope and centimeter distance, including
azimuth/elevation and activation; this visual correction does not alter the
microphone sound or defaults.

## Compatibility and sound recall

All published host IDs through 1065 remain in their original positions.
Canonical storage is appended at 1066, with a total host parameter count of
4564. Old holding damping (2), center (3), pressure (4), speed (5), travel (6),
angle (7), humanize (11), roll division (12), room (14), lateral (38), lean (39),
and their execution variation/mapping fields are hidden/reserved. Pitch and
recording variations remain alongside their shared bases. The old point-area
selector is also hidden; each recipe owns its own area. Internal readbacks and
packed profile/layout storage never appear in controls or search.

Before the first audio block, non-default authored legacy performance values,
position/load variations, and authored legacy execution profiles seed canonical
recipes. The resulting values are frozen into appended storage and a migration
marker is set. Later automation of retired performance knobs/CC mappings is
inert. Existing key/layout assignments and profile names remain readable. New
saves use canonical values. Standalone sessions use Common's validated v2 file
and import v1 mappings when no v2 file exists.

Old sessions are **not sample-identical**. Named material-specific force/time
boosts, tip/cut brightness offsets, the muted-technique gain switch, global
humanize multiplier, and the duplicate legacy room reverb have been removed.
The same physical recipe now behaves consistently across materials; material
differences come from construction/contact, and Common owns the room chain.
CC1 manual movement, CC24 optional note-off gating, panic and phrase keys remain.
The former default global execution CC20–23/25–26 assignments are retired;
placement displacement still uses the saved execution controller mode.

## Validation

`scripts/test.sh` checks retained-control response, retired-control inertness,
authored-state migration, independent physical fields, velocity source,
note-off/repeat behavior, block-size equivalence, every body/stroke combination,
sample-rate bounds, draft/copy/layout transactions, and the real native editor.
The execution CI workflow also builds VST3 adapters, compares native/Wasm samples,
and runs actual desktop/mobile browser profile, graph, panel, search, persistence
and touch-hold checks. Sound tests replace obsolete assertions that retired
global technique knobs must alter audio.
