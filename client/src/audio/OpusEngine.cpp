#include "OpusEngine.h"
#include <iostream>
#include <stdexcept>
#include <vector>

OpusEngine::OpusEngine() : encoder_(nullptr), decoder_(nullptr) {}

OpusEngine::~OpusEngine() {
    Destroy();
}

bool OpusEngine::Initialize() {
    int error;

    // 1. Initialize Encoder
    // Sample Rate: 48000 Hz, Channels: 1 (Mono), Application: VoIP
    encoder_ = opus_encoder_create(kSampleRate, kChannels, OPUS_APPLICATION_VOIP, &error);
    if (error != OPUS_OK) {
        std::cerr << "Failed to create opus encoder: " << opus_strerror(error) << std::endl;
        return false;
    }

    // 2. Configure Encoder Parameters (Crucial for low bandwidth & CPU)
    
    // Enable VBR (Variable Bit Rate)
    // OPUS_SET_VBR(1) allows the encoder to lower bitrate during silence/simple audio
    error = opus_encoder_ctl(encoder_, OPUS_SET_VBR(1));
    if (error != OPUS_OK) std::cerr << "Failed to set VBR: " << opus_strerror(error) << std::endl;

    // Enable DTX (Discontinuous Transmission)
    // OPUS_SET_DTX(1) stops sending packets during silence, saving massive bandwidth
    error = opus_encoder_ctl(encoder_, OPUS_SET_DTX(1));
    if (error != OPUS_OK) std::cerr << "Failed to set DTX: " << opus_strerror(error) << std::endl;

    // Set Bitrate Limit (16kbps)
    // OPUS_SET_BITRATE(16000) limits the average bitrate to 16kbps
    error = opus_encoder_ctl(encoder_, OPUS_SET_BITRATE(kBitrate));
    if (error != OPUS_OK) std::cerr << "Failed to set Bitrate: " << opus_strerror(error) << std::endl;

    // Set Complexity (0-10, default is 10)
    // Lower complexity saves CPU, higher gives better quality at same bitrate.
    // For "Extreme CPU Squeeze", we can lower it, but default is usually fine on modern CPUs.
    // Let's set it to 5 as a balanced default for now, or keep default. 
    // Given "CPU 压榨" (CPU Squeeze), let's set it to a lower value like 3 or 4 if needed, 
    // but the prompt emphasized VBR/DTX/Bitrate. I'll stick to the explicit requirements first.

    // 3. Initialize Decoder
    decoder_ = opus_decoder_create(kSampleRate, kChannels, &error);
    if (error != OPUS_OK) {
        std::cerr << "Failed to create opus decoder: " << opus_strerror(error) << std::endl;
        Destroy();
        return false;
    }

    return true;
}

void OpusEngine::Destroy() {
    if (encoder_) {
        opus_encoder_destroy(encoder_);
        encoder_ = nullptr;
    }
    if (decoder_) {
        opus_decoder_destroy(decoder_);
        decoder_ = nullptr;
    }
}

int OpusEngine::Encode(const std::vector<int16_t>& pcm_in, std::vector<uint8_t>& opus_out) {
    if (!encoder_) return -1;

    // Ensure input size matches frame size (e.g. 960 samples for 20ms at 48kHz)
    if (pcm_in.size() != kFrameSizeSamples) {
        // Handle error or buffering logic here if needed. 
        // For this engine, we assume the caller provides correct frame size.
        // Returning 0 or error code.
        // However, for robustness, we might just encode what we have if it's a valid frame size supported by Opus (2.5, 5, 10, 20, 40, 60ms)
        // But let's stick to strict 20ms for simplicity.
        return -1; 
    }

    // Resize output buffer to max possible size
    if (opus_out.size() < kMaxPacketSize) {
        opus_out.resize(kMaxPacketSize);
    }

    // Encode
    opus_int32 len = opus_encode(encoder_, pcm_in.data(), static_cast<int>(pcm_in.size()), opus_out.data(), static_cast<opus_int32>(opus_out.size()));

    if (len < 0) {
        std::cerr << "Opus encode failed: " << opus_strerror(len) << std::endl;
        return len;
    }

    // Resize to actual payload size (this is cheap, just updates size member)
    opus_out.resize(len);

    return len;
}

int OpusEngine::Decode(const std::vector<uint8_t>& opus_in, std::vector<int16_t>& pcm_out) {
    if (!decoder_) return -1;

    // Resize output buffer to expected frame size (or max frame size)
    if (pcm_out.size() < kFrameSizeSamples) {
        pcm_out.resize(kFrameSizeSamples);
    }

    // Decode
    // If opus_in is empty or null, it indicates packet loss (PLC)
    const unsigned char* data = opus_in.empty() ? nullptr : opus_in.data();
    opus_int32 len = static_cast<opus_int32>(opus_in.size());

    int samples = opus_decode(decoder_, data, len, pcm_out.data(), kFrameSizeSamples, 0);

    if (samples < 0) {
        std::cerr << "Opus decode failed: " << opus_strerror(samples) << std::endl;
        return samples;
    }

    // Resize to actual samples decoded
    pcm_out.resize(samples);

    return samples;
}
