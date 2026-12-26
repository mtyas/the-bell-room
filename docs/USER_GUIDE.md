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
- **Preset bar**: Step through the presets with `‹` and `›`, or click the name to open the [browser](#the-preset-browser). The button with the arrow keeps the sound as a preset of your own.
- **`Random bell`**: Forges a new bell. Undo brings the old one back.
- **Undo / Redo (Ctrl/Cmd+Z, Ctrl/Cmd+Shift+Z)**: Steps back and forth through what you changed in the window: controls, presets, bell sets and Random bell. Your own samples, impulse responses and the tuning aren't part of it, and neither is what the host automates.
- **Compare (`A B`)**: Two versions of the sound. Click to switch, right-click to copy the one you hear to the other. The undo steps start again after a switch.
- **Panic (`□`)**: Immediately stops all ringing voices and clears the reverb tail.
- **`Output`, meters and `Limiter`**: The final level, what leaves the plugin (from -48 dB to full level), and the switch that keeps the peaks below full level.

### The preset browser

![Preset browser](screenshots/presets.png)

- **Left**: `All presets`, `Favourites`, `Last used`, `My presets`, and the categories, each with the number of presets in it.
- **Search**: Looks through names, categories and descriptions.
- **Click** a preset to hear it with the keyboard below; double-click closes the browser as well. The arrow keys go up and down the list, and so do `‹` and `›` at the top.
- **The star** keeps a preset in your favourites, in every project.
- **`Random preset`**: One of those in the list.
- **Save**: Type a name, a category and a few words at the bottom. Right-click one of your presets (or click `⋯`) to rename it or move it to the bin. They are files in `Documents/mtyas/The Bell Room/Presets`; a folder in there is a category.

A preset leaves the stage alone: the number of bells, the light, the most voices, the temperament and the key switches. Your own recordings belong to the project, not to a preset.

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
- **`Record`**: Writes down every stroke that sounds, from the bells you shake, the keys and the ringing. When you stop, **`Drag to a track`** takes it to your DAW as MIDI, **`Save…`** writes a MIDI file, and **`Clear`** forgets it.
- **`MIDI out`**: Sends every stroke out of the plugin as it sounds, so that your DAW can record it on another track.
- **MIDI Feedback**: Incoming MIDI notes, velocity bursts, Mod Wheel (`CC1`), and Polyphonic Aftertouch animate the 3D hands and bells in real time. The top right corner shows the mod wheel, the aftertouch and the number of voices.

### From the stage to a MIDI track

Every stroke of a shake becomes a note of its own, with its own force. If your DAW was playing while you recorded, the take begins at the bar in which the first stroke fell: drop it there and it is in time.

A take starts with controller 3 at 127. It tells The Bell Room that every stroke is written out already, so the plugin adds no shaking of its own; the stage then shows `Playing a take`. This ends with controller 3 at 0 at the end of the take, or when playback stops. Delete the controller if you would like the notes to shake again.

Takes that you drag are kept in `Documents/mtyas/The Bell Room/Takes`.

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
- **The picture**: How one strike rises and dies away. Drag the grips for the attack, the impact and the two decays. The pale curve is the knock of the clapper.
- **The clapper**: `Brass ball` is round and warm, `Hard steel` a bright tick, `Soft felt` a thud without an edge, `Wood mallet` a hollow tock, `Glass bead` thin and high with two little bounces, and `Bowed swell` has no strike at all.
- **`Attack`** (`0.2–600 ms`), **`Impact`** (from a soft touch to a hard edge at the front of the note), **`Shimmer`** (a glitter tuned to the note), **`Sympathy`** (other partials ringing along).
- **`Rec. Decay`** and **`Bell Decay`**: How long the recordings and the bell model ring.

---

## 5. Swinging-Bell Doppler & Virtual Microphone Room

### Swing
A bell that swings towards the microphones and away rises and falls a little in pitch and level. The picture shows both for the next two seconds: drag the grip up for more swing and sideways for its rate.
- **`Swing`** (`0–100%`) and **`Swing Rate`** (`0.3–8.0 Hz`; it speeds up a little during shaking).
- **`Pitch ↔ Level`** (`-100%..+100%`): Only the pitch, both together as in nature (`0%`), or only the level.

### Tone
- **`Low` / `Band` / `High`**: The filter. Drag its curve sideways for **`Cutoff`** and up for **`Resonance`**. The green curve shows where the last strike has moved it.
- **`Tilt`**: A seesaw. Above zero the highs rise and the lows sink, below zero the other way round, up to 15 dB on each side. Drag the middle for the point it turns around, and either end for the **`Tilt`**.
- **`Velocity`**: How much harder strikes open the filter, or tip the tilt. **`Drive`**: Warm saturation. **`Width`**: The stereo image.

### Room and microphones
- **The picture**: The room from above. Drag the microphones anywhere, right up to the walls, the corner of the room for its size, and the strip on the right for their height. The dashed lines are the first echoes.
- **Space**: The room model, one of four recorded spaces, or your own impulse response with **`Load…`** (**`Remove`** takes it out again).
- **Microphones**: `XY`, `ORTF`, `Spaced pair`, `Mid-side` or `Binaural`. **Walls**: `Wood`, `Stone`, `Hall` or `Velvet`.
- **`Room Mix`**, **`Size`**, **`Decay`**, **`Damping`**, **`Pre-delay`** and **`Oct. Shimmer`** (a tail that climbs in octaves).

---

## 6. Factory Presets

The browser shows the 54 new presets first. The 24 of the first version come after them, in the category **Version 1**.

### Handbells
- **Bright Table**: A full octave on the table, struck with a lively brass clapper. Hard keys shake.
- **Steel Clappers**: Every stroke starts with a hard, bright tick. Impact sets how much.
- **Felt Choir**: Soft and round, with the other bells answering.
- **Wrist Shakes on the Wheel**: Hold a chord and raise the mod wheel: every bell is shaken for as long as it is up.
- **Martellato on Foam**: Struck on the padded table: a short note and a soft thud.
- **Mart Lift**: Struck on the table and lifted at once, so the bell opens up after the thud.
- **Echoes on the Table**: The ringing bell touches the table on every half beat of the song.
- **Gyro Handbells**: Long notes that turn in the air.

### Tower and ringing
- **Sunday Rounds**: Hold one key and eight bells ring down the scale, with that key as the tenor.
- **Plain Bob Minor**: Change ringing on six for as long as a key is held, heard from the ringing chamber.
- **Cambridge from the Churchyard**: Cambridge Surprise Major from 14 metres away.
- **Handbell Stedman**: Stedman Triples on handbells, close by.
- **Hunting in Sixteenths**: Plain hunt on glasses in time with the song: an arpeggiator with 350 years behind it.
- **Great Tenor**: One huge bell swinging slowly. Play it low.
- **Fire Alarm Tower**: Struck faster and faster. A light key gives a single stroke.

### Carillon and chimes
- **Market Square**: A carillon heard across the square, with crisp clappers.
- **Major-Third Carillon**: Bells cast with a major third, so that major chords sound clean.
- **Practice Keyboard**: The small bells in the player's cabin: dry, woody and quick.
- **Orchestral Chimes**: Tubular bells at the back of the stage, struck with a rawhide hammer.
- **Midnight Clock**: A tall clock in a dark hallway. The tilt takes the highs down and lifts the lows.
- **Doorbell**: Two friendly notes in the hall.

### Glass and crystal
- **Beads on Glasses**: Glass beads that hop on the rim: listen for the two little bounces after each stroke.
- **Glass Harmonica**: Wet fingers on the rims of glasses. Slow notes.
- **Ice Lantern**: Cold and thin, tilted towards the highs.
- **Goblet under Pressure**: Press into a held key and the glass starts to tremble. For keyboards with aftertouch.
- **Chandelier**: Hundreds of small drops touched by a draught. Hard keys set off more of them.
- **Music Box in a Snow Globe**: A tiny steel comb with a halo above it.

### Mallets
- **Warm Celesta**: Felt hammers on steel plates.
- **Wooden Glock**: A glockenspiel with wooden beaters: a clear "tock" at the front.
- **Gamelan Pair**: Two instruments tuned a little apart, beating against each other.
- **Muted Mallet Pulse**: Short, dark and dry. Good for patterns.
- **Double-Tap Metal**: Every stroke bounces once, in time with the song.
- **Vibes in the Next Room**: Soft mallets with a turning tremolo, heard through the wall.

### Bowls and gongs
- **Temple Bowl, Wood**: A singing bowl struck with the bare stick.
- **Temple Bowl, Rubbed**: The stick runs round the rim and the bowl begins to sing.
- **Deep Gong**: A heavy beater on a large gong. The pitch sinks as it opens.
- **Water Gong**: Dipped in water while it rings, so that the pitch bends.
- **Bowls in a Circle**: You sit in the middle: strike one and the others answer. For headphones.

### Sleigh and percussion
- **Sleigh Ride**: A strap of sleigh bells, shaken.
- **Sleigh on the Beat**: Eighth notes in time with the song, for as long as the key asks for them.
- **Alpine Herd**: Cows on the other side of the meadow.
- **Studio Cowbell**: Dry, close and hit with a stick.
- **Finger Cymbals**: A pair of small cymbals touched together.
- **Anvil**: Steel on steel in a stone workshop.

### Swells and air
- **Bowed Bronze**: A bow drawn over the rim of a church bell.
- **Shimmer Halo**: An octave above floats in the tail of the room.
- **Tide of Bells**: Rolled bells that swell with the wheel or with pressure.
- **Breath of a Cistern**: Very slow. Harder keys open it up.
- **Slow Swing**: Bells swinging past at arm's length.

### Film and shadows
- **Bell in the Fog**: Seventeen metres away, with nothing left of the highs.
- **Clockwork Dread**: A mechanism that ticks louder and louder.
- **Haunted Minor**: An old bell, out of tune with itself.
- **Falling Stars**: Each key scatters a handful of glass that speeds up and fades.
- **Ship's Bell at Night**: Two strokes on deck, swaying with the waves.

### Version 1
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
- Loading a preset leaves the ringing settings alone, unless the preset brings a method of its own. **Panic (`□`)** stands the bells.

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
