#pragma once
#include "Point.h"
#include <atomic>
#include <cstddef> // For size_t

// Set block size for 96kHz operation to maintain a reasonable render deadline.
constexpr size_t kAudioBlockSize = 128; 

// Data buffer, aligned for performance.
// Using Structure of Arrays (SoA) for better cache performance.
struct alignas(64) AudioBuffer {
    float x[kAudioBlockSize];
    float y[kAudioBlockSize];
};

// Separate struct for control state to avoid false sharing with the data buffer.
struct AudioBufferControl {
    std::atomic<uint8_t> active_buffer_idx{0};
    std::atomic<uint32_t> sequence_num{0}; // For diagnostics/telemetry
};
