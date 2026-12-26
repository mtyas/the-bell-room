# The Bell Room

**An expressive 3D hand-shaking hybrid modal & sampled bell instrument (`CLAP` / `VST3` / `AU` / `Standalone`) crafted by [Matthew Tyas (`mtyas`)](https://mtyas.com).**

[![Ko-fi](https://img.shields.io/badge/Support_on_Ko--fi-mtyas-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/mtyas)
[![Website](https://img.shields.io/badge/Website-mtyas.com-2c523f)](https://mtyas.com)
[![License](https://img.shields.io/badge/License-AGPLv3-e4be6f)](LICENSE)
[![Formats](https://img.shields.io/badge/Formats-CLAP%20%C2%B7%20VST3%20%C2%B7%20AU%20%C2%B7%20Standalone-1f3328)](../../releases)

![The Bell Room — 3D Stage & Shaking Engine](docs/screenshots/stage-3d.png)

---

## Highlights

- **Playable 3D Hand-Shaking Room**: Built with Three.js & GLTF rigged hands over an oak bell table. Grab any bell with your mouse/touch and wobble to shake it—or send MIDI notes, Velocity bursts, Mod Wheel, and Polyphonic Aftertouch and watch the 3D hands lift and shake the bells in real time.
- **Hybrid Sampled + 12-Partial Physical Modal Sound Engine**: Blends 18 embedded 48 kHz multi-velocity bell samples (`Handbell`, `Crystal`, `Bronze`) with a stereo 12-partial damped modal resonator bank.
- **5 Shaking Control Sources**: `Single Strike`, `Velocity` (harder hits shake more times), `Mod Wheel (CC1)`, `Poly Aftertouch` (per-note independent shaking), and `Hybrid`.
- **5 Shaking Algorithms**: `Natural Wrist`, `Pendulum Bounce` (2nd-order spring-clapper rim physics), `Tremolo Roll` (with DAW BPM sync), `Accelerando`, and `Double-Tap`, plus `Humanize`, `Taper`, and `Hand Damp`.
- **Bell Forge (Deep Sound Designer)**: Interactive 8-band harmonic partial sculptor, 10 bell material geometries, `Inharmonicity`, `Tierce Minor↔Major`, stereo `Eigenmode Warble`, clapper/mallet physics, pitch-locked shimmer, coupled **Swinging-Bell Doppler (Vibrato ↔ Tremolo)**, and a **3D Virtual Microphone & 6-Wall Room Reflections** engine.
- **Bell Sets & Techniques**: Eight families of bells (handbells, tower bells, carillon, chimes, glasses, sleigh bells, cowbells, temple bowls) and eleven ways to play them, from thumb damp to martellato, with key switches.
- **Change Ringing**: 22 rounds, hunts and methods on 5 to 12 bells, rung with the host, while keys are held or at once, with the method written out as you listen.
- **From the Stage to a MIDI Track**: Record the bells you shake with the mouse and drag them to your DAW, stroke by stroke, or send them out as MIDI while you play.
- **78 Presets and a Browser**: Categories, favourites, last used, search, descriptions, and your own presets.
- **Your Own Sounds**: Load bell recordings and impulse responses; they are saved in the project.
- **Tuning & Expression**: MPE, Scala files, MTS-ESP, OSC phone shaking, and separate outputs for each bell.
- **Edit in the Pictures**: Drag the partials, the ring-down, the shaking, the swing, the filter and the room, and watch what a sounding bell does to them. Every knob has a real value you can type, fine steps with Shift and a double-click reset. The window can be resized, and its size and page are kept in the project.
- **Clean Polyphonic Headroom**: Per-voice modal normalization, smooth polyphonic auto-headroom scaling, and a C¹-continuous master glue compressor & peak limiter keep even dense 8-note gong chords crystal clear.

---

## Screenshots

### Bell Forge — Sound Design Studio & Virtual Mic Room
![The Bell Room — Bell Forge](docs/screenshots/bell-forge.png)

### Preset Browser
![The Bell Room — Preset browser](docs/screenshots/presets.png)

### Tower — Bell Sets, Techniques & Change Ringing
![The Bell Room — Tower](docs/screenshots/tower.png)

### About Page
![The Bell Room — About Matthew Tyas](docs/screenshots/about-mtyas.png)

---

## Download & Installation

Pre-built binaries for **Windows (x64)** and **macOS (Universal arm64 + x86_64)** are available on the [Releases](../../releases) page.

### Windows (`The-Bell-Room-Windows-x64.zip`)
1. Extract the archive.
2. Run `scripts\install_plugins.ps1` in PowerShell (or manually copy `The Bell Room.clap` to `C:\Program Files\Common Files\CLAP\` and `The Bell Room.vst3` to `C:\Program Files\Common Files\VST3\`).
3. Optional: Launch `The Bell Room.exe` directly for standalone play.

### macOS (`The-Bell-Room-macOS-Universal.zip`)
1. Extract the archive and open Terminal in the extracted folder.
2. Run:
   ```bash
   chmod +x install_macos.sh && ./install_macos.sh
   ```
   This installs `.clap`, `.vst3`, `.component` (AU), and `.app` into `~/Library/Audio/Plug-Ins/` and `~/Applications/`, and clears the `com.apple.quarantine` attribute.
3. Rescan plugins in your DAW.

---

## Documentation

Read the full [**User Guide**](docs/USER_GUIDE.md) for detailed explanations of every parameter, shaking mode, Doppler motion control, Virtual Microphone placement, and the 78 factory presets.

---

## About the Creator

Created by **Matthew Tyas (`mtyas`)** — musician, sound designer, and independent audio developer.

- **Website**: [https://mtyas.com](https://mtyas.com)
- **Support on Ko-fi**: [https://ko-fi.com/mtyas](https://ko-fi.com/mtyas)
- **Plugin ID**: `com.mtyas.the-bell-room`

If you enjoy *The Bell Room* and want to support future free & open-source instruments, consider buying a coffee on [Ko-fi](https://ko-fi.com/mtyas).

---

## Building from Source

Requires **CMake 3.22+** and a **C++20** compiler (Visual Studio 2022 on Windows, Xcode Command Line Tools on macOS).

```bash
# Windows (x64)
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target BellRoomPlugin_CLAP BellRoomPlugin_VST3 BellRoomPlugin_Standalone BellRoomTests --parallel
.\build\Release\BellRoomTests.exe

# macOS (Universal arm64 + x86_64)
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target BellRoomPlugin_CLAP BellRoomPlugin_VST3 BellRoomPlugin_AU BellRoomPlugin_Standalone BellRoomTests --parallel
./build/BellRoomTests
```

---

## Credits & License

Licensed under the **GNU AGPLv3** ([LICENSE](LICENSE)).

- [JUCE 8](https://github.com/juce-framework/JUCE) (AGPLv3)
- [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) & [CLAP](https://github.com/free-audio/clap) (MIT)
- [Three.js](https://github.com/mrdoob/three.js) & [WebXR Input Profiles](https://github.com/immersive-web/webxr-input-profiles) (MIT)
- Wood Table & Brown Photostudio 02 textures/HDRI from [Poly Haven](https://polyhaven.com) (CC0)
