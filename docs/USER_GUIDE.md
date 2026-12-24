# The Bell Room — User Guide

Welcome to **The Bell Room** by **Matthew Tyas (`mtyas`)**. This guide covers every page, shaking algorithm, sound-design module, Doppler control, and virtual room acoustic setting.

---

## Table of Contents
1. [Top Toolbar & Workspace Pages](#1-top-toolbar--workspace-pages)
2. [Page 1: Stage & 3D Interaction](#2-page-1-stage--3d-interaction)
3. [The Shaking Engine](#3-the-shaking-engine)
4. [Page 2: Bell Forge (Sound Designer)](#4-page-2-bell-forge-sound-designer)
5. [Swinging-Bell Doppler & Virtual Microphone Room](#5-swinging-bell-doppler--virtual-microphone-room)
6. [Factory Presets](#6-factory-presets)
7. [Page 3: Tower](#7-page-3-tower)
8. [DAW & Controller Tips](#8-daw--controller-tips)

---

## 1. Top Toolbar & Workspace Pages

- **Page Tabs (`Stage` | `Bell Forge` | `Tower` | `About`)**: Switch between the 3D performance room, the deep bell synthesizer studio, the page for bell sets, techniques and change ringing, and the creator/credits page.
- **Preset Bar (`◀` / Dropdown / `▶`)**: Step through 24 factory presets spanning classic handbells, crystal goblets, church carillons, sleigh bells, Tibetan singing bowls, and dark temple gongs.
- **`✦ Forge Random`**: Generates a musical random bell configuration across Bell Forge parameters.
- **Undo / Redo (`↶` / `↷`, Ctrl/Cmd+Z, Ctrl/Cmd+Shift+Z)**: Steps back and forth through what you changed in the window: controls, presets, bell sets and Forge Random. Your own samples, impulse responses and the tuning aren't part of it, and neither is what the host automates.
- **Compare (`A B`)**: Two versions of the sound. Click to switch, right-click to copy the one you hear to the other. The undo steps start again after a switch.
- **Bell Count (`8` / `12` / `16`)**: Changes the number of visible bells on the oak table.
- **Room Lighting (`☀` / `🕯`)**: Toggles between cool Window Daylight and warm Evening Lamp lighting.
- **Reset Camera (`↺`)**: Restores the default 3D camera angle.
- **Panic (`■`)**: Immediately stops all ringing voices and clears the reverb tail.
- **Stereo Output Meter**: Live L/R output level bar.

---

## 2. Page 1: Stage & 3D Interaction

![Stage Screenshot](screenshots/stage-3d.png)

- **Mouse / Touch Play**: Click and hold any bell on the table to lift it, then wobble left/right or in small circles to shake it continuously. Release to set the bell back down (applying **Hand Damp**).
- **Camera**: Drag any empty area of the room (or right-drag anywhere) to orbit around the table; scroll to zoom.
- **MIDI Feedback**: Incoming MIDI notes, velocity bursts, Mod Wheel (`CC1`), and Polyphonic Aftertouch animate the 3D hands and bells in real time.

---

## 3. The Shaking Engine

Located in the bottom dock on the **Stage** page:

### Shake Control Sources
| Mode | Behavior |
| --- | --- |
| **Single** | Plays one clean strike per Note-On (classic bell sampler/synth behavior). |
| **Velocity** | Soft notes (`< 0.20` velocity) strike once; harder velocities trigger up to `Max Shakes` (1–16) scaled by velocity and `Intensity`. |
| **Mod Wheel** | Note-On strikes once; raising `CC1` while holding or sustaining notes shakes continuously, scaling speed and strength with `CC1`. |
| **Poly AT** | Per-note independent shaking driven by Polyphonic Aftertouch pressure (falls back to Channel Pressure on mono-AT controllers). Only the pressed keys shake! |
| **Hybrid** | Fires a Velocity shake burst on Note-On, then seamlessly hands over to Mod Wheel / Poly Aftertouch while notes remain held. |

### Shaking Algorithms
| Algorithm | Character |
| --- | --- |
| **Natural Wrist** | Alternating strong forward strokes and slightly softer return strokes with organic micro-timing jitter (`Humanize`). |
| **Pendulum Bounce** | 2nd-order spring-pendulum physics simulating a real bell body and swinging inner clapper bouncing off the rim. |
| **Tremolo Roll** | Tight, even orchestral handbell roll; supports DAW BPM locking via **`SYNC`** (`1/4`, `1/8`, `1/8T`, `1/16`, `1/16T`, `1/32`). |
| **Accelerando** | Progressively compresses shake intervals into an energetic flurry. |
| **Double-Tap** | Paired rhythmic strikes (`ba-dum ... ba-dum`) ideal for percussive bells and agogo patterns. |

### Shaking Parameters
- **`Rate` (`1.5–22.0 Hz`)**: Base shake speed (or beat division when `SYNC` is enabled).
- **`Max Shakes` (`1–16`)**: Maximum strikes per velocity burst.
- **`Intensity` (`0–100%`)**: Scales shake count, re-strike energy, and pendulum torque.
- **`Humanize` (`0–100%`)**: Adds natural timing and velocity micro-variations across consecutive strokes.
- **`Taper` (`-100%..+50%`)**: Shapes velocity decay (negative) or swell (positive) across velocity bursts.
- **`Hand Damp` (`0–100%`)**: Thumb-damping speed when you release a key (`0%` lets bells ring naturally; `100%` mutes briskly on release).

---

## 4. Page 2: Bell Forge (Sound Designer)

![Bell Forge Screenshot](screenshots/bell-forge.png)

### Card 1 — Hybrid Source & Tuning
- **Sample Bank (`Handbell` / `Crystal` / `Bronze`)**: Selects the 48 kHz multi-velocity sample set.
- **Sample / Modal Mix (`0–100%`)**: Morphs smoothly from 100% physical modal synthesis to 100% sampled bell playback.
- **Material Geometry**: 10 modal overtone ratio profiles (`Handbell Brass`, `Crystal Glass`, `Church Bronze`, `Tubular Chime`, `Tibetan Bowl`, `Celesta`, `Gamelan`, `Sleigh Bell`, `Cathedral Gong`, `Custom`).
- **`Hardness` / `Smp Pitch` / `Smp Decay` / `Octave`**: Adjusts soft/hard strike crossfade bias, sample transposition (`±12 st`), sample decay, and octave shift (`±2 oct`).
- **Tuning Temperament**: `Equal Temperament`, `Just Intonation`, `Pythagorean`, `Quarter-Comma Meantone`, or `Septimal (7-Limit) Just`.

### Card 2 — Modal Harmonics Sculptor
- **Interactive Partial Canvas**: Drag the 8 vertical bars directly (`Hum`, `Prime`, `Tierce`, `Quint`, `Super5`, `Upper`, `Shim`, `Air`) from `0%` to `150%`.
- **`Inharmonic` (`0.50–1.80`)**: Stretches or compresses overtone ratios (`< 1.0` celesta/harmonic, `> 1.0` gong/metallic).
- **`Tierce ±` (`-1.0..+1.0`)**: Morphs the 3rd partial continuously between a dark **Minor 3rd** bell and a bright **Major 3rd** bell.
- **`Hum Sub` / `Brightness` / `Pitch Droop`**: Sub-octave hum weight, upper-partial tilt, and strike-onset pitch droop (`±50 cents`).
- **`Warble` & `Warble Hz`**: Stereo eigenmode beating between slightly asymmetric bell axes.
- **`Modal Decay` & `HF Damp`**: Overall modal ring time and how quickly high overtones damp relative to the fundamental.

### Card 3 — Clapper, Shimmer & Bell Motion
- **Clapper / Mallet Material**: `Brass Ball`, `Hard Steel`, `Soft Felt`, `Wood Mallet`, `Glass Bead`, or `Bowed Swell` — shapes contact duration, high-frequency rolloff, and resonant mallet body.
- **`Impact` / `Attack` / `Shimmer` / `Sympathy`**: Controls clapper articulation level, attack/bow swell time (`0.2–600 ms`), pitch-locked harmonic shimmer partials, and sympathetic resonance halo.

---

## 5. Swinging-Bell Doppler & Virtual Microphone Room

### Swinging-Bell Doppler (`Card 3`)
Simulates the subtle acoustic motion of a handbell swinging closer to and further away from the microphones:
- **`Doppler` (`0–100%`)**: Depth of the swinging motion (rate subtly speeds up during active shaking).
- **`Swing Hz` (`0.3–8.0 Hz`)**: Base swing frequency.
- **`Vib↔Trem` (`-100%..+100%`)**:
  - `-100%`: Pure Doppler pitch vibrato.
  - `0%`: Naturally coupled pitch vibrato + distance amplitude tremolo + subtle far-swing air warmth.
  - `+100%`: Pure distance amplitude tremolo.

### Virtual Mic Room & Space (`Card 4`)
- **Interactive 2D Room Pad**:
  - **Drag horizontally** to move the stereo mic left/right (`Mic Position X`).
  - **Drag vertically** to move closer to or further from the oak bell table (`0.2–6.0 m`).
  - **Scroll** on the pad to adjust `Mic Height` (`0.3–3.5 m`).
  - **Double-click** to reset to center (`1.35 m`).
- **Mic Configuration**: `XY Coincident`, `ORTF Stereo`, `Spaced A/B`, `Mid-Side`, `Binaural` (models real ITD, ILD, directional proximity warmth, and binaural head-shadowing).
- **Room Surface**: `Wood Parlor`, `Stone Chapel`, `Concert Hall`, `Velvet Studio` — controls 6-wall 1st-order image-source early reflection absorption and decay character.
- **Filter, Drive & Reverb**: `LP`/`BP`/`HP`/`Tilt` filter, `Brass Drive` saturation, `Width`, `Reverb Mix`, `Room Size`, `Decay`, `Damping`, `Octave Shimmer` (`+12 st` feedback pitch shifter), and `LIMITER ON/OFF`.

---

## 6. Factory Presets

1. **Classic Bell Room (Vel Shake)** — Signature handbell hybrid + Natural Wrist velocity shakes
2. **Crystal Goblet (Poly AT)** — Pure crystal hybrid + per-note Poly Aftertouch tremolo
3. **Cast Church Bronze (Mod Wheel)** — Deep bronze + Mod Wheel Pendulum Bounce
4. **Original Pure Handbell** — Authentic 100% sampled handbell, Single Strike
5. **Original Pure Crystal** — Authentic 100% sampled crystal bell
6. **Original Pure Bronze** — Authentic 100% sampled bronze bell
7. **Cathedral Carillon** — Minor tierce carillon in a distant Stone Chapel
8. **Sleigh Bell Flurry** — High shimmer + Pendulum Bounce velocity bursts
9. **Tibetan Singing Bowl** — Long bowed attack, rich warble beating, binaural room
10. **Celesta Music Box** — Harmonic celesta partials, Soft Felt mallet, Velvet Studio
11. **Ethereal Shimmer Halo** — Bowed crystal + 68% octave shimmer reverb
12. **Gamelan Metallophone** — Stretched inharmonicity + wide eigenmode beating
13. **Haunting Minor Bell** — Deep minor tierce in a Stone Chapel
14. **Tubular Chimes** — Resonant orchestral chime ratios + Hard Steel strike
15. **Dark Temple Gong** — Sub-heavy bronze gong with wide polyphonic headroom
16. **Tinkerbell Sparkle** — Sparkling upper partials + Accelerando velocity flurry
17. **Double-Tap Agogo** — Percussive woody/metallic bell + Double-Tap sync
18. **Expressive Hybrid Choir Bell** — Hybrid Velocity + AT/Mod control with lush shimmer
19. **English Handbell Choir** — Tuned handbells that answer each other
20. **Handbells: Martellato** — Short notes struck on the table
21. **Village Tower** — Tower bells heard in the ringing chamber; try it with a ringing method
22. **Town Carillon** — Carillon bells in a village church
23. **Wine Glasses in a Cistern** — Rubbed-glass partials with a very long tail
24. **Alpine Cowbells** — Clanking velocity shakes

---

## 7. Page 3: Tower

![Tower Screenshot](screenshots/tower.png)

### Bell Set
`As Forged` is the sound you set in Bell Forge. The other eight are families of bells with their own partials: `Handbells`, `Tower Bells`, `Carillon`, `Chimes`, `Glasses`, `Sleigh Bells`, `Cowbells` and `Temple Bowls`. Clicking one also sets the clapper, decay, sample blend and bell size that suit it; change them afterwards as you like. (Automating the *Bell Set* parameter from your DAW changes only the partials.)

- **`Bell Size`**: How much a bell's size follows its note. At `100%` low bells ring long and dark and high ones short. C5 stays the same.
- **`Answering`**: Undamped bells nearby ring along quietly when a note shares their partials.

### Technique
`Ring`, `Let Vibrate`, `Thumb Damp`, `Pluck`, `Martellato`, `Martellato Lift`, `Mallet`, `Muted Mallet`, `Echo`, `Tower Swing` and `Gyro`. Switch **`KEYS C0–A♯0`** on to change technique while you play: those eleven keys then pick one each and make no sound (MIDI notes 12 to 22). Moving the Technique control takes over again.

### Change Ringing
Pick a method and the bells ring it by themselves: rounds, plain hunting, Plain Bob, Grandsire, Stedman, Kent Treble Bob, and the Cambridge, London, Yorkshire and Bristol Surprise methods, on 5 to 12 bells. The sheet shows the plain course with the lines of the treble (red) and bell 2 (blue), and marks the row being rung.

- **When**: `With the host's playback`, `While keys are held` (the lowest key held is the tenor) or `At once`.
- **`SYNC`**: One bell for each division of the host's tempo. Without it, **`Bell Gap`** sets the time between bells.
- **`Tenor`**: The note of the lowest bell. **`Uneven`**: how far the striking wanders, as it does with people on the ropes.
- Loading a preset leaves the ringing settings alone. **Panic (`■`)** stands the bells.

### Your Bells & Spaces
- **`Load recordings…`**: Up to 12 of your own bells (WAV, AIFF, FLAC, OGG, MP3; the first 12 seconds of each). They replace the built-in sample banks. A note in the file name sets the pitch (`Bell C#5`, `ding 60`, with C4 = 60); otherwise it is worked out from the sound. Two files named `… soft` and `… hard` become one bell that follows velocity. Use `−` and `+` to correct a note, and turn **Sample / Modal Mix** up to hear them.
- **Space**: `Cathedral`, `Village Church`, `Ringing Chamber`, `Stone Cistern`, or your own impulse response, in place of the Room Model's tail. `Reverb Mix` sets the amount; Room Size, Decay, Damping and Shimmer belong to the Room Model only.

Your sounds are saved inside the project, so it keeps working if the files move. It also makes the project bigger.

### Tuning, MPE & Phone
- **Tuning**: Built-in scales, your own Scala files (`.scl`, `.kbm`), or an MTS-ESP master. Leave the temperament in Bell Forge on `Equal Temperament` when you use one of these.
- **`MPE`**: Every note bends and shakes on its own (channels 2–16). **Pitch wheel** sets the range of an ordinary wheel.
- **`PHONE SHAKING`**: Shake a phone to ring the bell that sounded last. Use any app that sends its accelerometer as OSC messages with three numbers, and give it the address and port shown. `/bell/1` to `/bell/16` with a value from 0 to 1 strikes that bell. While this is on, any device on your network can send to it. It is off by default and is not saved with the project.
- **`LOW-POWER 3D`**: Half the frames and no shadows on the Stage page.
- **`SPLIT OUTPUTS`**: Bells 1 to 8 (and 9 to 16) each leave through their own stereo pair, if you have switched that output on in your DAW. They then leave the main output, and the room and reverb with it.

---

## 8. DAW & Controller Tips

- **CLAP Polyphonic Aftertouch**: Use the `.clap` format in Bitwig Studio, REAPER, FL Studio, or Cubase for per-note Poly Aftertouch shaking (`Poly AT` or `Hybrid` mode).
- **Standard MIDI Keyboards**: Use `Velocity` or `Mod Wheel` (`CC1`) if your controller does not send Poly Aftertouch.
- **Sustain Pedal (`CC64`)**: Holding sustain keeps bells ringing and allows continuous Mod Wheel / Poly AT shaking even after keys are lifted.
