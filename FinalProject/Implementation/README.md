# Simple JUCE Reverb

A lightweight, real-time stereo/mono algorithmic reverb plugin built with JUCE (`juce_dsp` and `juce_audio_processors`) for MTEC-353.

## 1. Overview

**Simple JUCE Reverb** is a focused algorithmic reverberator designed for low CPU overhead, deterministic real-time audio execution, and immediate parameter control.

- **Key Features:**
  - Real-time mono and stereo processing via `juce::dsp::Reverb`
  - Four core parameters (`Room Size`, `Damping`, `Wet`, `Dry`) bound through `AudioProcessorValueTreeState` (APVTS)
  - Full DAW state recall (`getStateInformation` / `setStateInformation`)
  - Headless audio-thread safety (no heap allocations or UI dependencies in `processBlock`)
- **Audio Processing Capabilities:**
  - Processes floating-point audio buffers in-place (`ProcessContextReplacing`) across standard host sample rates (44.1 kHz, 48 kHz, 96 kHz, etc.) and variable block sizes.

## 2. Installation

### System Requirements
- **OS:** macOS (Apple Silicon / Intel), Windows, or Linux
- **Compiler:** C++17-compatible compiler (Clang, MSVC, or GCC)
- **Build Tools & Dependencies:** CMake 3.22+ and JUCE (`juce_audio_utils`, `juce_dsp`, included at `../../JUCE` or discoverable via `CMAKE_PREFIX_PATH`)

### Build Instructions
1. Open a terminal in `FinalProject/Implementation/`.
2. Configure with CMake:
   ```bash
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   ```
3. Build the target:
   ```bash
   cmake --build build --config Release
   ```

### Pre-built Binaries
- Built VST3, AU, and Standalone binaries are placed inside `build/SimpleJuceReverb_artefacts/Release/` (and copied to standard system plugin folders when `COPY_PLUGIN_AFTER_BUILD` succeeds).

### Troubleshooting Common Build Issues
- **`Could NOT find a package configuration file provided by "JUCE"`:** Ensure `../../JUCE/CMakeLists.txt` exists or pass `-DCMAKE_PREFIX_PATH=/path/to/JUCE` during `cmake -B build`.
- **Sample rate / buffer size mismatch after host transport jump:** `prepareToPlay()` resets and re-initializes the DSP processor cleanly whenever the host updates stream specs.

## 3. Usage Guide

### Quick Start
1. Launch **Simple JUCE Reverb** as a Standalone app or load it on an audio/bus track inside a DAW (such as Cubase, Nuendo, or Ableton Live).
2. Route an input signal (dry instrument, synth, or test impulse) into the plugin.
3. Adjust **Wet** and **Room Size** to taste.

### Parameters
| Parameter | Range | Units | Perceptual Effect |
| :--- | :---: | :---: | :--- |
| `roomSize` (Room Size) | `0.00` – `1.00` | Normalized (0–1) | Scales reverb decay time and perceived room space |
| `damping` (Damping) | `0.00` – `1.00` | Normalized (0–1) | Attenuates high-frequency reflections in the tail (higher = darker tail) |
| `wetLevel` (Wet) | `0.00` – `1.00` | Normalized (0–1) | Controls level of reverberated wet signal |
| `dryLevel` (Dry) | `0.00` – `1.00` | Normalized (0–1) | Controls level of unprocessed dry signal |

### Input / Output Specifications
- **Channel Layouts:** Mono-to-Mono and Stereo-to-Stereo
- **Sample Format:** 32-bit float (`float`)
- **Sample Rates:** Any host-supported sample rate (typically 44.1 kHz – 96 kHz)
- **MIDI:** Not used (`acceptsMidi() = false`, `producesMidi() = false`)

### GUI Navigation
- Four rotary knobs (`Room Size`, `Damping`, `Wet`, `Dry`) arranged horizontally with numeric readouts below each knob (see `docs/images/ui_mockup.svg`).
- Drag vertically or horizontally on a knob to adjust values.

### Keyboard Shortcuts / MIDI Mappings
- Host DAW automation and MIDI CC learn can be mapped directly to the exposed `roomSize`, `damping`, `wetLevel`, and `dryLevel` parameters.

## 4. Examples

- **Tight Room (`roomSize = 0.25`, `damping = 0.65`, `wet = 0.25`, `dry = 0.85`):** Adds subtle spatial depth and warmth without washing out transient articulation.
- **Large Hall / Ambient Tail (`roomSize = 0.85`, `damping = 0.30`, `wet = 0.50`, `dry = 0.70`):** Creates a long, evolving tail suitable for sustained chords, pads, or electroacoustic textures.
- **Demo Recordings:**
  - `audio/demos/01_dry_vs_wet_pluck.wav` — Dry plucked note followed by reverberated stereo tail
  - `audio/demos/02_small_room_damped.wav` — Tight room setting (`roomSize = 0.25`, `damping = 0.72`)
  - `audio/demos/03_large_hall_tail.wav` — Large hall decay (`roomSize = 0.88`, `damping = 0.25`)

## 5. Known Limitations

- **Current Quirks:** `width` is fixed to `1.0f` and `freezeMode` is fixed to `0.0f` in the current minimal UI.
- **Performance Constraints:** Single-threaded block processing per plugin instance; running dozens of heavy instances at very small buffer sizes (e.g., 32–64 samples) depends on host CPU headroom.
- **Platform-Specific Issues:** AU validation and plugin scanning locations follow macOS conventions; Windows VST3 paths follow standard `Common Files\VST3`.
- **Future Improvements:** Add smoothed parameter ramps (`juce::SmoothedValue`), pre-delay, stereo width control, and preset management.
