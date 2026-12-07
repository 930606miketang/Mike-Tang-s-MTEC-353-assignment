# DESIGN.md — Simple JUCE Reverb

## 1. Architecture Overview

### System Relationship
`SimpleReverbAudioProcessor` owns the `juce::dsp::Reverb` DSP instance and `juce::AudioProcessorValueTreeState` (`apvts`), while `SimpleReverbAudioProcessorEditor` provides a lightweight rotary UI attached to `apvts`. Audio DSP operates independently of the editor so processing continues even when no GUI is open.

### Threading Model
- **Audio Thread (`processBlock`, `prepareToPlay`):** Executes real-time audio processing. Reads parameter values via `std::atomic<float>::load()` and clamps them safely without heap allocations, locks, or GUI calls.
- **Message / GUI Thread (`createEditor`, `paint`, `resized`, `SliderAttachment`):** Updates rotary sliders and labels asynchronously when parameters change or the window is resized.
- **Host Serialization Thread (`getStateInformation`, `setStateInformation`):** Converts `apvts` state to/from XML binary blobs for DAW session save/recall.

### Class Hierarchy (Pseudocode)
```text
juce::AudioProcessor
 └── SimpleReverbAudioProcessor
      ├── owns juce::AudioProcessorValueTreeState apvts
      ├── owns juce::dsp::Reverb reverb
      └── creates SimpleReverbAudioProcessorEditor (juce::AudioProcessorEditor)
           └── holds SliderAttachment instances -> apvts parameters
```

### Design Patterns
- **Model–View / Parameter Decoupling (`APVTS` + `SliderAttachment`):** Parameter state lives in `apvts` rather than inside UI widgets.
- **RAII / Smart Pointers:** `std::unique_ptr` manages slider attachments and XML serialization objects; `juce::ScopedNoDenormals` guards denormal floating-point performance within the scope of `processBlock`.

## 2. DSP Implementation

### Core Algorithm & Signal Flow
`juce::dsp::Reverb` implements a Freeverb-style feedback algorithmic reverberator using parallel comb filters with low-pass damping in the feedback loop followed by series all-pass diffusion filters:

- **Feedback Comb Filter with Loop Damping:**
  $$y_c[n] = x[n] + g \cdot h_{lp}(y_c[n - D_c])$$
  where $D_c$ is delay length in samples, $g$ is feedback gain controlled by `roomSize`, and $h_{lp}$ attenuates high frequencies according to `damping`.
- **All-Pass Diffuser:**
  $$y_{ap}[n] = -a \cdot x_{ap}[n] + x_{ap}[n - D_{ap}] + a \cdot y_{ap}[n - D_{ap}]$$
- **Dry / Wet Output Mix:**
  $$y_{out}[n] = g_{dry} \cdot x[n] + g_{wet} \cdot y_{wet}[n]$$

```text
Input (Mono/Stereo)
  ├──> Dry Path (dryLevel) ─────────────────────────┐
  └──> juce::dsp::Reverb (roomSize, damping, wet) ─┴─> (+) ─> Output
```

### Optimizations & Buffer Management
- `juce::dsp::AudioBlock<float>` wraps `juce::AudioBuffer<float>` in-place via `juce::dsp::ProcessContextReplacing<float>`, avoiding extra sample copies.
- Internal delay buffers are allocated in `prepareToPlay()` via `reverb.prepare(spec)` rather than during `processBlock()`.
- `juce::ScopedNoDenormals` prevents CPU spikes from subnormal float values in recursive filter tails.

## 3. Key Technical Decisions

1. **Decision:** Use `juce::dsp::Reverb` instead of writing a custom delay-network reverb from scratch.
   - **Alternatives Considered:** Custom Schroeder/FDN delay lines with manual `std::vector` ring buffers.
   - **Rationale:** Reliable, battle-tested C++ DSP under tight project time constraints with clean sample-rate and channel handling.
   - **Trade-offs:** Less low-level control over exact comb/all-pass tap lengths and early-reflection routing.

2. **Decision:** Manage parameters via `juce::AudioProcessorValueTreeState` (`apvts`) and read via `std::atomic<float>*`.
   - **Alternatives Considered:** Direct member variables written from the GUI thread.
   - **Rationale:** Thread-safe parameter access, host automation exposure, and automatic DAW state serialization.
   - **Trade-offs:** Slightly more setup boilerplate than raw float fields.

3. **Decision:** Enforce `std::clamp` on parameter values inside `processBlock()`.
   - **Alternatives Considered:** Trusting host parameter ranges without runtime clamping.
   - **Rationale:** Defensive real-time programming against out-of-range automation values or malformed host calls.
   - **Trade-offs:** Adds four lightweight clamp operations per audio block (negligible CPU cost).

4. **Decision:** Keep `width = 1.0f` and `freezeMode = 0.0f` fixed in this minimal revision.
   - **Alternatives Considered:** Exposing all six `Reverb::Parameters` fields as sliders immediately.
   - **Rationale:** Keeps the UI focused, readable, and easy to verify before the deadline.
   - **Trade-offs:** Stereo width and infinite freeze require code changes to expose.

5. **Decision:** Process in-place using `AudioBlock` + `ProcessContextReplacing`.
   - **Alternatives Considered:** Allocating a separate wet buffer inside `processBlock()`.
   - **Rationale:** Zero per-block heap allocations and lower memory traffic.
   - **Trade-offs:** Overwrites the input buffer in-place (standard for insert effects).

## 4. Performance Analysis

- **CPU Usage Across Buffer Sizes:** Low single-digit CPU usage per instance on modern desktop CPUs at typical DAW buffer sizes (128, 256, 512, 1024 samples); smaller buffer sizes (32–64 samples) increase callback frequency and host overhead proportionally.
- **Memory Footprint:** Minimal static footprint consisting of the processor/editor objects and pre-allocated delay lines sized for the configured sample rate and channel count.
- **Optimization & Verification:** Verified zero heap allocations inside `processBlock()` and enabled `ScopedNoDenormals` to keep tail decay CPU steady.

## 5. Testing Strategy

- **Build & Headless Verification:** Compile cleanly via CMake in a fresh build directory and verify `prepareToPlay()` + `processBlock()` execution without opening the editor.
- **Audio Quality Verification:** Test with impulses (`audio/test/impulse_test.wav`), dry instrument/synth recordings, and extreme parameter settings (`roomSize` low vs. high, `damping` low vs. high, `wetLevel` 0.0 to 1.0) to check for clicks, runaway feedback, or DC/denormal issues.
- **Edge Cases:** Zero-sample blocks, mismatched input/output channel counts (`isBusesLayoutSupported`), and invalid/empty state blobs in `setStateInformation()`.

## 6. Code Walkthrough

### Critical Section 1: `SimpleReverbAudioProcessor::processBlock()` (`src/PluginProcessor.cpp`)
- **Why Chosen:** Centralizes real-time safety (`ScopedNoDenormals`), channel/sample guards, atomic parameter reads, range clamping, and in-place DSP processing.
- **Edge Cases Handled:** Returns early if channel count or sample count is zero; clears extra output channels if output channels exceed input channels; falls back safely if an atomic pointer is null.
- **Performance & Future Improvements:** Runs in O(N) per block with zero allocations; a future upgrade can add `juce::SmoothedValue<float>` for zipper-free rapid parameter automation.

### Critical Section 2: `SimpleReverbAudioProcessor::createParameterLayout()` (`src/PluginProcessor.cpp`)
- **Why Chosen:** Defines parameter IDs, display names, ranges, step sizes, and defaults in one place for both host automation and UI attachments.
- **Edge Cases Handled:** Uses explicit `NormalisableRange<float>` bounds (`0.0f` to `1.0f`) so host automation stays within valid bounds.
- **Performance & Future Improvements:** Called once during construction; can be extended with additional parameters (such as pre-delay or width) without changing the editor attachment pattern.
