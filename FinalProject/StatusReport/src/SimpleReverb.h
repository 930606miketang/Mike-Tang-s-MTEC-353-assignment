#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace simple_reverb {

struct ReverbParams {
    float mix = 0.40f;      // 0.0 (dry) to 1.0 (wet)
    float feedback = 0.75f; // 0.0 to 0.90 decay feedback
};

class AudioEffect {
public:
    virtual ~AudioEffect() = default;
    virtual void prepare(double sampleRate, int maxBlockSize) = 0;
    virtual void processBlock(float* left, float* right, int numSamples) = 0;
    virtual void reset() = 0;
};

class SimpleDelayComb {
public:
    void allocate(std::size_t delaySamples);
    void reset() noexcept;
    float process(float input, float feedback) noexcept;

private:
    std::vector<float> buffer_;
    std::size_t index_ = 0;
    float lowpassState_ = 0.0f;
};

class SimpleReverb : public AudioEffect {
public:
    static constexpr std::size_t kNumDelays = 4;
    static constexpr float kMaxFeedback = 0.90f;
    static constexpr float kDampingCoeff = 0.35f;
    static constexpr float kInputScale = 0.25f;
    static constexpr float kSmoothRate = 0.002f;

    void prepare(double sampleRate, int maxBlockSize) override;
    void processBlock(float* left, float* right, int numSamples) override;
    void reset() override;

    void setParameters(const ReverbParams& params) noexcept;

private:
    ReverbParams target_{};
    float smoothMix_ = 0.40f;
    float smoothFeedback_ = 0.75f;

    std::array<SimpleDelayComb, kNumDelays> delaysL_;
    std::array<SimpleDelayComb, kNumDelays> delaysR_;
};

} // namespace simple_reverb
