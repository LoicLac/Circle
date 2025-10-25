// ==============================================================================
// SHARED PROTOCOL - SIMPLIFIED COORDINATE-ONLY VERSION
// ==============================================================================
// This file must be identical on:
// - Daisy Seed (C++ / Arduino)
// - Receiver (Raspberry Pi, ESP32, etc.)
// ==============================================================================

#pragma once
#include <cstdint>

// Binary packet structure for SPI communication
// Total size: 4 bytes (2 bytes X + 2 bytes Y)
// Only coordinate packets are sent - no metadata packets
struct __attribute__((packed)) PlotterPacket {
    uint16_t x;  // Screen X coordinate (4-715 for 720x720 display, 4px margin)
    uint16_t y;  // Screen Y coordinate (4-715 for 720x720 display, 4px margin)
};

// Protocol configuration
// - SPI clock: 20 MHz
// - Mode: SPI_MODE0 (CPOL=0, CPHA=0)
// - Bit order: MSB First
// - Packet rate: 1 kHz (1 packet per millisecond)
// - Packet size: 4 bytes (uint16_t x, uint16_t y)

// Protocol version (increment when changing packet structure)
#define PLOTTER_PROTOCOL_VERSION 4

