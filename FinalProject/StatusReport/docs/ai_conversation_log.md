# AI Development Partnership Log (`docs/ai_conversation_log.md`)

> **Course:** MTEC-353: Advanced Audio Programming  
> **Project:** Simple Stereo Reverb Plugin  
> **Author:** Mike Tang (Xing Quan Tang)  

This log documents **5 specific AI-assisted development exchanges** during the simple reverb prototype phase.

---

## Exchange 1 — Simple Damped Feedback Delay Line
* **Category:** Successful AI Assistance (Algorithm & Code)
* **Goal:** Implement a minimal feedback delay line with built-in high-frequency damping so the reverb tail sounds warm.
* **Prompt Summary:** Asked for the simplest possible C++ feedback comb filter with fixed low-pass damping.
* **AI Output / Code Example:**
  ```cpp
  float SimpleDelayComb::process(float input, float feedback) noexcept {
      const float delayed = buffer_[index_];
      lowpassState_ = delayed * (1.0f - SimpleReverb::kDampingCoeff)
                    + lowpassState_ * SimpleReverb::kDampingCoeff;
      buffer_[index_] = input + lowpassState_ * feedback;
      index_ = (index_ + 1) % buffer_.size();
      return delayed;
  }
  ```
* **Evaluation & Outcome:** **Worked after modification.** Wrapped state updates in `cleanFloat()` to prevent denormal CPU slowdowns when the tail decays to silence.

---

## Exchange 2 — Unsafe Buffer Allocation Inside `processBlock()`
* **Category:** Failed AI Attempt (Misunderstanding Real-Time Constraints)
* **Goal:** Ensure delay buffers are allocated before audio processing.
* **Prompt Summary:** Asked how to initialize delay line lengths safely.
* **AI Output / Code Example:**
  ```cpp
  // Rejected: allocates memory inside the audio callback
  void processBlock(float* left, float* right, int numSamples) {
      if (buffer_.empty()) buffer_.resize(1499, 0.0f);
  }
  ```
* **Evaluation & Outcome:** **Rejected.** Allocating memory in `processBlock()` risks audio dropouts. Moved all `allocate()` calls into `prepare()`.

---

## Exchange 3 — Fixing Clipping When Summing 4 Delay Lines
* **Category:** Successful AI Assistance (Debugging Suggestion)
* **Goal:** Stop output clipping on loud chord inputs when `mix > 0.5`.
* **Prompt Summary:** Described output distortion when summing 4 parallel delay lines.
* **AI Output / Code Example:**
  ```cpp
  constexpr float kInputScale = 0.25f;
  wetL += delaysL_[i].process(dryL * kInputScale, smoothFeedback_);
  ```
* **Evaluation & Outcome:** **Worked.** Scaling input by `0.25f` kept output amplitude safely within `[-1.0, 1.0]`.

---

## Exchange 4 — Over-Engineered FDN & Modulation Proposal
* **Category:** Failed AI Attempt (Over-Engineered Solution)
* **Goal:** Keep the reverb plugin architecture as simple and lightweight as possible.
* **Prompt Summary:** Asked for a clean C++ class layout for a basic stereo reverb.
* **AI Output / Code Example:**
  ```cpp
  // Rejected: overly complex multi-bus FDN/LFO modulation architecture
  template <size_t Channels, typename FeedbackMatrix, typename LFOModulator>
  class ModulatedFDNReverb : public GraphNode { ... };
  ```
* **Evaluation & Outcome:** **Rejected.** Way too complex for a minimal reverb plugin. Replaced with a straightforward 4-delay `SimpleReverb` class.

---

## Exchange 5 — Minimal WAV Test Runner & Tail Flush
* **Category:** Successful AI Assistance (Code Generation Modified to Fit)
* **Goal:** Render `audio/input/*.wav` to `audio/output/*.wav` without external dependencies.
* **Prompt Summary:** Requested a minimal C++ WAV reader/writer and CLI loop to produce test audio files.
* **AI Output / Code Example:**
  ```cpp
  const std::size_t tailFrames = static_cast<std::size_t>(audio.sampleRate * 2.0);
  audio.left.resize(audio.left.size() + tailFrames, 0.0f);
  audio.right.resize(audio.right.size() + tailFrames, 0.0f);
  ```
* **Evaluation & Outcome:** **Worked after modification.** Added 16-bit PCM output clamping and render timing logs in `src/main.cpp`.
