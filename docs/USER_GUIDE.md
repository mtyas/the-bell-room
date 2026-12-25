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
- **Preset bar (`‹` / list / `›`)**: Step through 24 factory presets, grouped by kind.
- **`Random bell`**: Forges a new bell. Undo brings the old one back.
- **Undo / Redo (Ctrl/Cmd+Z, Ctrl/Cmd+Shift+Z)**: Steps back and forth through what you changed in the window: controls, presets, bell sets and Random bell. Your own samples, impulse responses and the tuning aren't part of it, and neither is what the host automates.
- **Compare (`A B`)**: Two versions of the sound. Click to switch, right-click to copy the one you hear to the other. The undo steps start again after a switch.
- **Panic (`□`)**: Immediately stops all ringing voices and clears the reverb tail.
- **`Output`, meters and `Limiter`**: The final level, what leaves the plugin (from -48 dB to full level), and the switch that keeps the peaks below full level.

The window can be resized: everything in it grows and shrinks together. Its size and the open page are saved in the project.

### Every control works the same way

| Do this | To |
| --- | --- |
| Drag a knob up or down, or turn the mouse wheel over it | Change it |
| Hold Shift while you drag | Change it in fine steps |
| Double-click a knob or a grip in a picture | Go back to the usual value |
| Click the number under a knob | Type a value, such as `1.2 kHz` or `C4` |
| Right-click a knob | Open its menu |
| Drag the round grips in the pictures | Change the sound where you see it |
| Rest the pointer on anything | Read what it does |

The gold arc round a knob is its setting. The green mark beside it shows where the swing, the velocity or your controllers move it while a bell sounds. Controls that can't be heard at the moment are drawn faint, and their tooltip says why.

---

## 2. Page 1: Stage & 3D Interaction

![Stage Screenshot](screenshots/stage-3d.png)

- **Mouse / Touch Play**: Click and hold any bell on the table to lift it, then wobble left/right or in small circles to shake it continuously. Release to set the bell back down (applying **Hand Damp**). Hold Shift for a soft strike.
- **Bells, light and view**: The buttons at the top left choose 8, 12 or 16 bells, `Day` or `Evening` light, and bring the first view of the room back.
- **Camera**: Drag any empty area of the room (or right-drag anywhere) to orbit around the table; scroll to zoom.
- **MIDI Feedback**: Incoming MIDI notes, velocity bursts, Mod Wheel (`CC1`), and Polyphonic Aftertouch animate the 3D hands and bells in real time. The top right corner shows the mod wheel, the aftertouch and the number of voices.

---

## 3. The Shaking Engine

Below the room on the **Stage** page. The picture shows every shake that a key will give, with its time and force. Drag the first grip for the rate and the strength, and the last one for the number of shakes and the taper.

### Shake Control Sources
| Mode | Behavior |
| --- | --- |
| **Single strike** | Plays one clean strike per Note-On (classic bell sampler/synth behavior). |
| **Velocity** | Soft notes (`< 0.20` velocity) strike once; harder velocities trigger up to `Shakes` (1–16) scaled by velocity and `Strength`. |
| **Mod Wheel** | Note-On strikes once; raising `CC1` while holding or sustaining notes shakes continuously, scaling speed and strength with `CC1`. |
| **Aftertouch** | Per-note independent shaking driven by Polyphonic Aftertouch pressure (falls back to Channel Pressure on mono-AT controllers). Only the pressed keys shake! |
| **Hybrid** | Fires a Velocity shake burst on Note-On, then seamlessly hands over to Mod Wheel / Poly Aftertouch while notes remain held. |

### Shaking Algorithms
| Algorithm | Character |
| --- | --- |
| **Natural Wrist** | Alternating strong forward strokes and slightly softer return strokes with organic micro-timing jitter (`Humanize`). |
| **Pendulum** | 2nd-order spring-pendulum physics simulating a real bell body and swinging inner clapper bouncing off the rim. |
| **Tremolo** | Tight, even orchestral handbell roll; supports DAW BPM locking via **`Sync`** (`1/4`, `1/8`, `1/8T`, `1/16`, `1/16T`, `1/32`). |
| **Accelerando** | Progressively compresses shake intervals into an energetic flurry. |
| **Double-Tap** | Paired rhythmic strikes (`ba-dum ... ba-dum`) ideal for percussive bells and agogo patterns. |

### Shaking Parameters
- **`Rate` (`1.5–22.0 Hz`)**: Base shake speed (or beat division when `Sync` is on).
- **`Shakes` (`1–16`)**: Maximum strikes per velocity burst.
- **`Strength` (`0–100%`)**: Scales shake count, re-strike energy, and pendulum torque.
- **`Humanize` (`0–100%`)**: Adds natural timing and velocity micro-variations across consecutive strokes.
- **`Taper` (`-100%..+50%`)**: Shapes velocity decay (negative) or swell (positive) across velocity bursts.
- **`Hand Damp` (`0–100%`)**: Thumb-damping speed when you release a key (`0%` lets bells ring naturally; `100%` mutes briskly on release).

---

## 4. Page 2: Bell Forge (Sound Designer)

![Bell Forge Screenshot](screenshots/bell-forge.png)

Play the keyboard below while you work: lower on a key is louder. **`Hold to shake`** shakes the C5 bell for as long as you hold it.

### Bell
- **Bell model**: Ten families of partials (`Handbell Brass`, `Crystal Glass`, `Church Bronze`, `Tubular Chime`, `Tibetan Bowl`, `Celesta`, `Gamelan`, `Sleigh Bell`, `Cathedral Gong`, `Custom`).
- **Recordings (`Handbell` / `Crystal` / `Bronze`)**: The 48 kHz sample set, with soft and hard takes.
- **The slider between them**: From the bell model alone to the recordings alone.
- **`Hardness`**: Leans towards the soft or the hard recordings. **`Rec. Pitch`** tunes them (`±12 st`). **`Octave`** moves everything (`±2`).
- **Temperament**: `Equal`, `Just intonation`, `Pythagorean`, `Quarter-comma meantone` or `Septimal just`. **Most voices**: how many bells can ring at once.

### Partials
- **The picture**: Drag the eight bars (`Hum` to `Air`) from `0` to `150`. The green marks show how loud each partial really is, with the bell model, the brightness and the last strike.
- **`Brightness`** and **`High Damp`**: How loud the upper partials are, and how much sooner they die away.
- **`Hum`**: The weight of the octave below. **`Tierce`** (`-1..+1`): From a dark minor third to a bright major one.
- **`Stretch`** (`0.50–1.80×`): Narrower or wider partials, from celesta to gong. **`Droop`**: How far the pitch falls after the strike.
- **`Warble`** and **`Warble Rate`**: The slow beating of a bell that isn't quite round.

### Strike and ring
- **The picture**: How one strike rises and dies away. Drag the grips for the attack and the two decays.
- **The clapper**: `Brass ball`, `Hard steel`, `Soft felt`, `Wood mallet`, `Glass bead` or `Bowed swell`.
- **`Attack`** (`0.2–600 ms`), **`Impact`** (the knock of the clapper), **`Shimmer`** (a glitter tuned to the note), **`Sympathy`** (other partials ringing along).
- **`Rec. Decay`** and **`Bell Decay`**: How long the recordings and the bell model ring.

---

## 5. Swinging-Bell Doppler & Virtual Microphone Room

### Swing
A bell that swings towards the microphones and away rises and falls a little in pitch and level. The picture shows both for the next two seconds: drag the grip up for more swing and sideways for its rate.
- **`Swing`** (`0–100%`) and **`Swing Rate`** (`0.3–8.0 Hz`; it speeds up a little during shaking).
- **`Pitch ↔ Level`** (`-100%..+100%`): Only the pitch, both together as in nature (`0%`), or only the level.

### Tone
- **`Low` / `Band` / `High` / `Tilt`**: The filter. Drag its curve sideways for **`Cutoff`** and up for **`Resonance`**. The green curve shows where the last strike has moved it.
- **`Velocity`**: How much harder strikes open the filter. **`Drive`**: Warm saturation. **`Width`**: The stereo image.

### Room and microphones
- **The picture**: The room from above. Drag the microphones anywhere, the corner of the room for its size, and the strip on the right for their height. The dashed lines are the first echoes.
- **Space**: The room model, one of four recorded spaces, or your own impulse response with **`Load…`** (**`Remove`** takes it out again).
- **Microphones**: `XY`, `ORTF`, `Spaced pair`, `Mid-side` or `Binaural`. **Walls**: `Wood`, `Stone`, `Hall` or `Velvet`.
- **`Room Mix`**, **`Size`**, **`Decay`**, **`Damping`**, **`Pre-delay`** and **`Oct. Shimmer`** (a tail that climbs in octaves).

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

### Set of bells
`As forged` is the sound you set in Bell Forge. The other eight are families of bells with their own partials: `Handbells`, `Tower Bells`, `Carillon`, `Chimes`, `Glasses`, `Sleigh Bells`, `Cowbells` and `Temple Bowls`. Clicking one also sets the clapper, decay, sample blend and bell size that suit it; change them afterwards as you like. (Automating the *Bell Set* parameter from your DAW changes only the partials.)

- **`Size`**: How much a bell's size follows its note. At `100%` low bells ring long and dark and high ones short. C5 stays the same.
- **`Answering`**: Undamped bells nearby ring along quietly when a note shares their partials.

### Technique
`Ring`, `Let Vibrate`, `Thumb Damp`, `Pluck`, `Martellato`, `Martellato Lift`, `Mallet`, `Muted Mallet`, `Echo`, `Tower Swing` and `Gyro`. Switch **`Key switches`** on to change technique while you play: those eleven keys then pick one each and make no sound (MIDI notes 12 to 22). Moving the Technique control takes over again.

### Change Ringing
Pick a method and the bells ring it by themselves: rounds, plain hunting, Plain Bob, Grandsire, Stedman, Kent Treble Bob, and the Cambridge, London, Yorkshire and Bristol Surprise methods, on 5 to 12 bells. The sheet shows the plain course with the lines of the treble (red) and bell 2 (blue), and marks the row being rung.

- **Rings**: `With the host's playback`, `While keys are held` (the lowest key held is the tenor) or `At once`.
- **`Sync`**: One bell for each division of the host's tempo. Without it, **`Bell Gap`** sets the time between bells.
- **`Tenor`**: The note of the lowest bell. **`Uneven`**: how far the striking wanders, as it does with people on the ropes.
- Loading a preset leaves the ringing settings alone. **Panic (`□`)** stands the bells.

### Your own recordings and spaces
- **`Load recordings…`**: Up to 12 of your own bells (WAV, AIFF, FLAC, OGG, MP3; the first 12 seconds of each). They replace the built-in sample banks. A note in the file name sets the pitch (`Bell C#5`, `ding 60`, with C4 = 60); otherwise it is worked out from the sound. Two files named `… soft` and `… hard` become one bell that follows velocity. Use `−` and `+` to correct a note, and move the slider in the Bell Forge towards **Recordings** to hear them.
- **Space**: `Cathedral`, `Village Church`, `Ringing Chamber`, `Stone Cistern`, or your own impulse response, in place of the Room Model's tail. `Room Mix` sets the amount; Size, Decay, Damping and Shimmer belong to the Room Model only.

Your sounds are saved inside the project, so it keeps working if the files move. It also makes the project bigger.

### Tuning and setup
- **Tuning**: Built-in scales, your own Scala files (`.scl`, `.kbm`), or an MTS-ESP master. Leave the temperament in Bell Forge on `Equal` when you use one of these.
- **`MPE`**: Every note bends and shakes on its own (channels 2–16). **Pitch wheel** sets the range of an ordinary wheel.
- **`Phone shaking`**: Shake a phone to ring the bell that sounded last. Use any app that sends its accelerometer as OSC messages with three numbers, and give it the address and port shown. `/bell/1` to `/bell/16` with a value from 0 to 1 strikes that bell. While this is on, any device on your network can send to it. It is off by default and is not saved with the project.
- **`Low-power 3D`**: Half the frames and no shadows on the Stage page.
- **`Split outputs`**: Bells 1 to 8 (and 9 to 16) each leave through their own stereo pair, if you have switched that output on in your DAW. They then leave the main output, and the room and reverb with it.

---

## 8. DAW & Controller Tips

- **CLAP Polyphonic Aftertouch**: Use the `.clap` format in Bitwig Studio, REAPER, FL Studio, or Cubase for per-note Poly Aftertouch shaking (`Aftertouch` or `Hybrid` mode).
- **Standard MIDI Keyboards**: Use `Velocity` or `Mod Wheel` (`CC1`) if your controller does not send Poly Aftertouch.
- **Sustain Pedal (`CC64`)**: Holding sustain keeps bells ringing and allows continuous Mod Wheel / Poly AT shaking even after keys are lifted.
