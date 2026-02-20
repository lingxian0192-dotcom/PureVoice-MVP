#pragma once

#include <vector>
#include <cstdint>
#include <opus.h>

class OpusEngine {
public:
    OpusEngine();
    ~OpusEngine();

    // Initialize the encoder and decoder
    bool Initialize();

    // Clean up resources
    void Destroy();

    // Encode PCM data (input) into Opus packet (output)
    // Returns number of bytes encoded, or negative error code
    int Encode(const std::vector<int16_t>& pcm_in, std::vector<uint8_t>& opus_out);

    // Decode Opus packet (input) into PCM data (output)
    // Returns number of samples decoded, or negative error code
    int Decode(const std::vector<uint8_t>& opus_in, std::vector<int16_t>& pcm_out);

private:
    OpusEncoder* encoder_;
    OpusDecoder* decoder_;

    // Constants strictly enforced by requirements
    static constexpr int kSampleRate = 48000;
    static constexpr int kChannels = 1;
    static constexpr int kBitrate = 16000;
    static constexpr int kFrameSizeMs = 20; // 20ms frame size is standard for VoIP
    static constexpr int kFrameSizeSamples = kSampleRate * kFrameSizeMs / 1000; // 48000 * 20 / 1000 = 960 samples
    static constexpr int kMaxPacketSize = 4000; // Max Opus packet size
};
