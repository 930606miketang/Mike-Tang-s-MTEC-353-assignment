#include "SimpleReverb.h"
#include <algorithm>
#include <cmath>

namespace simple_reverb {

namespace {
// Prime delay lengths at 44.1 kHz (left and right slightly offset for stereo)
constexpr std::array<std::size_t, SimpleReverb::kNumDelays> kDelays44kL = {1499, 1723, 1987, 2281};
constexpr std::array<std::size_t, SimpleReverb::kNumDelays> kDelays44kR = {1523, 1747, 2011, 2309};
constexpr float kDenormalOffset = 1.0e-24f;

inline float cleanFloat(float x) noexcept {
    if (!std::isfinite(x)) return 0.0f;
    x += kDenormalOffset;
    x -= kDenormalOffset;
    return x;
}
} // namespace

void SimpleDelayComb::allocate(std::size_t delaySamples) {
    buffer_.assign(std::max<std::size_t>(1, delaySamples), 0.0f);
    index_ = 0;
    lowpassState_ = 0.0f;
}

void SimpleDelayComb::reset() noexcept {
    std::fill(buffer_.begin(), buffer_.end(), 0.0f);
    index_ = 0;
    lowpassState_ = 0.0f;
}

float SimpleDelayComb::process(float input, float feedback) noexcept {
    if (buffer_.empty()) return 0.0f;

    const float delayed = buffer_[index_];
    // Fixed one-pole damping filter inside feedback loop for warm decay
    lowpassState_ = cleanFloat(delayed * (1.0f - SimpleReverb::kDampingCoeff)
                             + lowpassState_ * SimpleReverb::kDampingCoeff);
    buffer_[index_] = cleanFloat(input + lowpassState_ * feedback);

    index_ = (index_ + 1) % buffer_.size();
    return delayed;
}

void SimpleReverb::prepare(double sampleRate, int /*maxBlockSize*/) {
    const double rate = (sampleRate > 0.0) ? sampleRate : 48000.0;
    const double scale = rate / 44100.0;

    for (std::size_t i = 0; i < kNumDelays; ++i) {
        delaysL_[i].allocate(static_cast<std::size_t>(std::round(kDelays44kL[i] * scale)));
        delaysR_[i].allocate(static_cast<std::size_t>(std::round(kDelays44kR[i] * scale)));
    }
    reset();
}

void SimpleReverb::reset() {
    for (std::size_t i = 0; i < kNumDelays; ++i) {
        delaysL_[i].reset();
        delaysR_[i].reset();
    }
    smoothMix_ = target_.mix;
    smoothFeedback_ = target_.feedback;
}

void SimpleReverb::setParameters(const ReverbParams& params) noexcept {
    target_.mix = std::clamp(params.mix, 0.0f, 1.0f);
    target_.feedback = std::clamp(params.feedback, 0.0f, kMaxFeedback);
}

void SimpleReverb::processBlock(float* left, float* right, int numSamples) {
    if (left == nullptr || right == nullptr || numSamples <= 0) return;

    for (int n = 0; n < numSamples; ++n) {
        // Smooth parameters per sample to avoid clicks
        smoothMix_ += kSmoothRate * (target_.mix - smoothMix_);
        smoothFeedback_ += kSmoothRate * (target_.feedback - smoothFeedback_);

        const float dryL = cleanFloat(left[n]);
        const float dryR = cleanFloat(right[n]);

        float wetL = 0.0f;
        float wetR = 0.0f;
        for (std::size_t i = 0; i < kNumDelays; ++i) {
            wetL += delaysL_[i].process(dryL * kInputScale, smoothFeedback_);
            wetR += delaysR_[i].process(dryR * kInputScale, smoothFeedback_);
        }

        left[n] = cleanFloat((1.0f - smoothMix_) * dryL + smoothMix_ * wetL);
        right[n] = cleanFloat((1.0f - smoothMix_) * dryR + smoothMix_ * wetR);
    }
}

} // namespace simple_reverb
