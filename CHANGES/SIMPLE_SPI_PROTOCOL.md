# Simple SPI Coordinate Protocol - Receiver Guide

**Protocol Version**: 4 (Coordinate-only)

---

## Overview

The Daisy Seed sends **only XY coordinates** via SPI at 1 kHz. No metadata, no packet types, no headers.

---

## SPI Configuration

| Parameter | Value |
|-----------|-------|
| **Mode** | SPI_MODE0 (CPOL=0, CPHA=0) |
| **Clock** | 20 MHz |
| **Bit Order** | MSB First |
| **Packet Rate** | Configurable: 1-8 kHz (default 4 kHz) |
| **Packet Size** | 4 bytes (fixed) |

---

## Packet Structure

Every packet is exactly **4 bytes**:

```
Byte 0-1: uint16_t x  (little-endian)
Byte 2-3: uint16_t y  (little-endian)
```

### Coordinate Range

- **Default**: 4 to 715 (for 720x720 display with 4px margin)
- **Configurable**: Adjust `SCREEN_MIN` and `SCREEN_MAX` on Daisy side

### Example Packet

```
0x68 0x01 0x68 0x01  →  x=360, y=360 (center of screen)
```

---

## Receiver Implementation

### C/C++ (ESP32, Raspberry Pi, STM32)

```cpp
#include <cstdint>

struct __attribute__((packed)) PlotterPacket {
    uint16_t x;
    uint16_t y;
};

void spi_receive_loop() {
    PlotterPacket packet;
    
    while (true) {
        // Read 4 bytes from SPI
        spi_read_bytes((uint8_t*)&packet, 4);
        
        // Draw point at (x, y)
        draw_pixel(packet.x, packet.y);
    }
}
```

### Python (Raspberry Pi with spidev)

```python
import spidev
import struct

spi = spidev.SpiDev()
spi.open(0, 0)  # Bus 0, Device 0
spi.max_speed_hz = 20000000
spi.mode = 0

while True:
    # Read 4 bytes
    data = spi.readbytes(4)
    
    # Unpack as two uint16_t (little-endian)
    x, y = struct.unpack('<HH', bytes(data))
    
    # Draw point at (x, y)
    draw_pixel(x, y)
```

---

## No Special Handling Required

- No packet type checking
- No magic headers
- No metadata packets
- Just read 4 bytes, plot, repeat

---

## Timing

The packet rate is configurable in `platformio.ini` via `SPI_SEND_INTERVAL_US`:

| Rate | Interval | Comment |
|------|----------|---------|
| 1 kHz | 1000 µs | Slow, clear shapes |
| 2 kHz | 500 µs | Medium speed |
| 4 kHz | 250 µs | **Default**, fast rendering |
| 8 kHz | 125 µs | Very fast, dense points |

- **Transmission time**: ~1.6 µs per packet at 20 MHz
- **Idle time**: Depends on configured rate (e.g., 248.4 µs at 4 kHz)

You can poll or use interrupts - the packet rate is slow enough for either approach.

---

## Display Mapping

If your display has a different resolution, scale coordinates:

```cpp
// Map from Daisy range (4-715) to your display (0-1023)
int display_x = map(packet.x, 4, 715, 0, 1023);
int display_y = map(packet.y, 4, 715, 0, 1023);
```

---

## Runtime Mode Switching (Button on D28)

The Daisy Seed can switch between two SPI source modes using a button on **D28**:

### Visual Mode (Default)
- Generates coordinates via `ProcessVisual()` 
- Slow, clear shapes for plotting/visualization
- Visual rate = audio frequency / `VISUAL_SLOWDOWN_FACTOR`
- Shows raw engine output (no audio processing)

### DAC Monitor Mode
- Samples **actual DAC output** after ALL processing
- Includes: sonification, DC blocking, gain (P8), wavefolder/saturation
- Fast, dense points showing real-time audio output
- Samples at configured SPI rate (e.g., 8 kHz)
- **Shows exactly what you hear from audio output!**

**How to switch**: Press button on D28 (active LOW, connect to GND when pressed)

---

## That's It!

The protocol is intentionally minimal. Just read 4 bytes at configured rate and plot the coordinates.

