#include "SimpleReverb.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct WavData {
    uint32_t sampleRate = 48000;
    std::vector<float> left;
    std::vector<float> right;
};

bool loadWav(const std::string& path, WavData& wav) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    char header[12];
    in.read(header, 12);
    if (std::strncmp(header, "RIFF", 4) != 0 || std::strncmp(header + 8, "WAVE", 4) != 0) return false;

    uint16_t format = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    std::vector<int16_t> pcm;

    while (in && !in.eof()) {
        char id[4];
        uint32_t size = 0;
        in.read(id, 4);
        if (!in) break;
        in.read(reinterpret_cast<char*>(&size), 4);
        if (!in) break;

        if (std::strncmp(id, "fmt ", 4) == 0) {
            in.read(reinterpret_cast<char*>(&format), 2);
            in.read(reinterpret_cast<char*>(&channels), 2);
            in.read(reinterpret_cast<char*>(&rate), 4);
            in.seekg(6, std::ios::cur);
            in.read(reinterpret_cast<char*>(&bits), 2);
            if (size > 16) in.seekg(size - 16, std::ios::cur);
        } else if (std::strncmp(id, "data", 4) == 0) {
            if (format != 1 || bits != 16) return false;
            pcm.resize(size / sizeof(int16_t));
            in.read(reinterpret_cast<char*>(pcm.data()), size);
        } else {
            in.seekg(size, std::ios::cur);
        }
    }

    if (pcm.empty() || channels == 0) return false;
    const std::size_t frames = pcm.size() / channels;
    wav.sampleRate = rate;
    wav.left.resize(frames);
    wav.right.resize(frames);

    for (std::size_t i = 0; i < frames; ++i) {
        const float l = static_cast<float>(pcm[i * channels]) / 32768.0f;
        const float r = (channels > 1) ? static_cast<float>(pcm[i * channels + 1]) / 32768.0f : l;
        wav.left[i] = l;
        wav.right[i] = r;
    }
    return true;
}

bool saveWav(const std::string& path, const WavData& wav) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;

    const uint16_t channels = 2, bits = 16, align = 4;
    const uint32_t rate = wav.sampleRate, byteRate = rate * align;
    const std::size_t frames = std::min(wav.left.size(), wav.right.size());
    const uint32_t dataBytes = static_cast<uint32_t>(frames * align);
    const uint32_t riffSize = 36 + dataBytes;

    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&riffSize), 4);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    const uint32_t fmtSize = 16;
    const uint16_t format = 1;
    out.write(reinterpret_cast<const char*>(&fmtSize), 4);
    out.write(reinterpret_cast<const char*>(&format), 2);
    out.write(reinterpret_cast<const char*>(&channels), 2);
    out.write(reinterpret_cast<const char*>(&rate), 4);
    out.write(reinterpret_cast<const char*>(&byteRate), 4);
    out.write(reinterpret_cast<const char*>(&align), 2);
    out.write(reinterpret_cast<const char*>(&bits), 2);
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&dataBytes), 4);

    for (std::size_t i = 0; i < frames; ++i) {
        const int16_t l = static_cast<int16_t>(std::lrintf(std::clamp(wav.left[i], -1.0f, 1.0f) * 32767.0f));
        const int16_t r = static_cast<int16_t>(std::lrintf(std::clamp(wav.right[i], -1.0f, 1.0f) * 32767.0f));
        out.write(reinterpret_cast<const char*>(&l), 2);
        out.write(reinterpret_cast<const char*>(&r), 2);
    }
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: SimpleReverb <input.wav> <output.wav> [mix] [feedback]\n";
        return 1;
    }

    simple_reverb::ReverbParams params;
    if (argc >= 4) params.mix = std::stof(argv[3]);
    if (argc >= 5) params.feedback = std::stof(argv[4]);

    WavData audio;
    if (!loadWav(argv[1], audio)) {
        std::cerr << "Error reading input WAV.\n";
        return 1;
    }

    // Append 2 seconds of silence so the reverb tail finishes cleanly
    const std::size_t tailFrames = static_cast<std::size_t>(audio.sampleRate * 2.0);
    audio.left.resize(audio.left.size() + tailFrames, 0.0f);
    audio.right.resize(audio.right.size() + tailFrames, 0.0f);

    constexpr int kBlockSize = 512;
    simple_reverb::SimpleReverb reverb;
    reverb.setParameters(params);
    reverb.prepare(static_cast<double>(audio.sampleRate), kBlockSize);

    const auto t0 = std::chrono::high_resolution_clock::now();
    for (std::size_t i = 0; i < audio.left.size(); i += kBlockSize) {
        const int n = static_cast<int>(std::min<std::size_t>(kBlockSize, audio.left.size() - i));
        reverb.processBlock(audio.left.data() + i, audio.right.data() + i, n);
    }
    const auto t1 = std::chrono::high_resolution_clock::now();

    if (!saveWav(argv[2], audio)) {
        std::cerr << "Error writing output WAV.\n";
        return 1;
    }

    const double renderMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    const double audioMs = (static_cast<double>(audio.left.size()) / audio.sampleRate) * 1000.0;

    std::cout << "Output: " << argv[2]
              << " | mix=" << params.mix
              << ", feedback=" << params.feedback
              << std::fixed << std::setprecision(2)
              << " | Render: " << renderMs << " ms (" << (renderMs / audioMs * 100.0) << "% CPU)\n";

    return 0;
}
