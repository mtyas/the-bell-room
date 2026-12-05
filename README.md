# The Bell Room — CLAP / VST3 / AU Bell Instrument

An expressive physical-modal + sampled bell instrument plugin featuring an interactive 3D hand-shaking stage, selectable MIDI shaking algorithms, coupled Doppler vibrato/tremolo motion, virtual microphone & 6-wall room acoustics, and an extensive **Bell Forge** sound designer.

Built with **JUCE 8**, **clap-juce-extensions**, and **Three.js**.

## Features

- **Hybrid Sound Engine**: Blends 18 embedded 48 kHz multi-velocity bell samples (`Handbell`, `Crystal`, `Bronze`) with a 12-partial stereo physical modal resonator bank.
- **Expressive Shaking Engine**:
  - **Control Sources**: `Single Strike`, `Velocity` (harder hits shake more times), `Mod Wheel (CC1)`, `Poly Aftertouch` (per-note independent shaking), and `Hybrid`.
  - **5 Shaking Algorithms**: `Natural Wrist`, `Pendulum Bounce` (2nd-order clapper physics), `Tremolo Roll` (with DAW BPM tempo sync), `Accelerando`, and `Double-Tap`.
  - **Hand Damp**: Natural thumb-damping on note release.
- **Bell Forge (Page 2 Sound Designer)**:
  - Interactive 8-band **Partial Harmonic Sculptor**, 10 material geometries (`Handbell Brass`, `Crystal Glass`, `Church Bronze`, `Tubular Chime`, `Tibetan Bowl`, `Celesta`, `Gamelan`, `Sleigh Bell`, `Cathedral Gong`, `Custom`), `Inharmonicity`, `Tierce Minor/Major`, `Eigenmode Stereo Warble`, `Strike Pitch Droop`, and 5 historical tuning temperaments.
  - **Clapper & Shimmer Physics**: `Brass Ball`, `Hard Steel`, `Soft Felt`, `Wood Mallet`, `Glass Bead`, `Bowed Swell` + pitch-locked harmonic shimmer + sympathetic resonance.
  - **Swinging-Bell Doppler Motion**: Coupled vibrato + distance tremolo (`Vib ↔ Trem` morph) accelerated by active shake energy.
  - **Virtual Microphone & 6-Wall Room Acoustics**: Interactive 2D Room/Mic Placement Pad with 5 mic setups (`XY`, `ORTF`, `Spaced A/B`, `Mid-Side`, `Binaural`), 4 room surfaces (`Wood Parlor`, `Stone Chapel`, `Concert Hall`, `Velvet Studio`), 8-channel Hadamard FDN reverb, +12st octave shimmer, and polyphonic auto-headroom + C¹-continuous master limiter.
- **3D Hand-Shaking Stage (Page 1)**: Real-time Three.js room with animated 3D hands lifting and shaking bells in response to mouse gestures, MIDI notes, velocity bursts, Mod Wheel, and Poly Aftertouch.

## Installation

Download the latest archive from the [Releases](../../releases) page:

- **Windows (`The-Bell-Room-Windows-x64.zip`)**:
  - Extract and run `scripts/install_plugins.ps1` in PowerShell, or manually copy `The Bell Room.clap` to `C:\Program Files\Common Files\CLAP\` and `The Bell Room.vst3` to `C:\Program Files\Common Files\VST3\`.
- **macOS (`The-Bell-Room-macOS-Universal.zip`)**:
  - Extract and run `./install_macos.sh` in Terminal to install `.clap`, `.vst3`, `.component` (AU), and `.app` into your user `~/Library/Audio/Plug-Ins/` and `~/Applications/` folders and clear quarantine attributes.

## Building from Source

Requires CMake 3.22+ and a C++20 compiler (Visual Studio 2022 on Windows, Xcode Command Line Tools on macOS).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target BellRoomPlugin_CLAP BellRoomPlugin_VST3 BellRoomPlugin_Standalone BellRoomTests --parallel
```

On macOS, add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` and include `BellRoomPlugin_AU` for Audio Unit builds.

## Credits

- **JUCE 8** (AGPLv3 / Commercial)
- **clap-juce-extensions** & **CLAP** (MIT)
- **Three.js** & **WebXR Input Profiles** (MIT)
- **Wood Table** & **Brown Photostudio 02** textures/HDRI from Poly Haven (CC0)
