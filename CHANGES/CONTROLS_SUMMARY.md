# Complete Controls Summary

## Hardware Interface

### Encoders (Rotary)

#### Encoder 1 (D24/D25) - Engine Selection
**Switches between 7 parametric engines:**
1. Lissajous
2. Harmonic XY
3. Polygon
4. Rose Polar
5. Trochoid
6. Superellipse
7. Superformula

#### Encoder 2 (D26/D27) - Sonifier Selection
**Switches between 2 sonification modes:**
1. **XY Direct** - Stereo spatial (L=X, R=Y)
2. **Mono Radius** - Direct pitch with Haas stereo width (L/R=radius with delay)

### Button (Digital Input)

#### D28 - SPI Source Mode Toggle
**Switches between two SPI output sources:**
1. **Visual Mode** (default) - Generates coordinates via `ProcessVisual()` for slow, clear shapes
2. **DAC Monitor Mode** - Samples actual DAC output for fast, audio-rate visualization

- **Wiring**: Active LOW (connect button between D28 and GND)
- **Debouncing**: 200ms built-in debounce
- **LED Feedback**: None (consider adding external LED if needed)

### Analog Inputs (Faders/Pots)

#### A0 - Global Rotation Frequency (frot)
- **Range**: Configurable via `platformio.ini` (default: C1-C9, 32.70 Hz - 8.4 kHz)
- **Function**: Controls animation speed and pitch (1V/octave standard)
- **Mapping**: Exponential (octave-based, musical scaling)
- **Configuration**: Edit `FROT_MIN_OCTAVE` and `FROT_MAX_OCTAVE` in platformio.ini
- **Default Example**: 
  - 0% = 32.70 Hz (C1)
  - 50% = 185 Hz (F#3)
  - 100% = 8,372 Hz (C9)

#### A1-A7 - Engine-Specific Parameters
Each engine maps these 7 parameters differently according to its mathematical model.

**Common mappings:**
- **A1 (P2)**: Primary shape parameter (alpha, N sides, k petals, etc.)
- **A2 (P3)**: Aspect XY ratio (0.25 to 4.0x, logarithmic)
- **A3 (P4)**: Secondary shape parameter (beta, roundness, gamma, etc.)
- **A4-A7 (P5-P8)**: Engine-specific modulations

### SPI Output (D7)
- **Rate**: Configurable (1-8 kHz, default 4 kHz via `platformio.ini`)
- **Protocol**: Coordinate-only (4 bytes: uint16_t x, y)
- **Function**: Sends XY coordinates to display device
- **Source Mode**: Switchable via D28 button (Visual or DAC Monitor)
- **Independent**: Runs separately from audio (no interference)

### Audio Output
- **Rate**: 96,000 Hz (96 kHz)
- **Channels**: Stereo (Left/Right)
- **Quality**: 24-bit DAC
- **Processing**: DC-blocked, anti-aliased
- **Speed**: Full frot frequency (e.g., 440 Hz → 440 Hz tone)

### Visual Output (SPI)
- **Speed**: frot / 100 (e.g., 440 Hz shape → 4.4 Hz rotation)
- **Purpose**: Slow rotation for clear plotter visualization
- **Note**: Audio and visual are synchronized but run at different speeds

## Quick Reference

### To Change Engine:
**Rotate Encoder 1** (D24/D25)

### To Change Sonifier:
**Rotate Encoder 2** (D26/D27)
- Position 0 = XY Direct (stereo)
- Position 1 = Mono Radius (pitch)

### To Control Speed:
**Adjust A0 fader**
- Low = 1 Hz (slow rotation)
- High = 100 kHz (ultra-fast, ultrasonic)

### To Tune Shape:
**Adjust A1-A7 faders** based on current engine

## Sonifier Comparison

| Feature | XY Direct | Mono Radius |
|---------|-----------|-------------|
| **Output** | True stereo (L≠R) | Pseudo-stereo (Haas effect) |
| **Pitch** | Complex (depends on engine) | Direct (frot = frequency) |
| **Character** | Spatial, immersive | Tonal, musical, wide |
| **Stereo Width** | Natural XY separation | Haas effect (0-20ms delay) |
| **Use Case** | Visualization sync, stereo field | Musical pitch control |
| **Best For** | Lissajous, complex shapes | Musical performance, bass |

## Frequency Examples (Mono Radius Mode)

With **A0 fader** controlling frot:

| A0 Position | frot | Musical Note (approx) |
|-------------|------|----------------------|
| 25% | 10 Hz | Sub-bass rumble |
| 35% | 31 Hz | Low B |
| 45% | 100 Hz | G2 |
| 55% | 316 Hz | E♭4 |
| 60% | 500 Hz | B4 |
| 65% | 1 kHz | B5 (high) |
| 75% | 3.16 kHz | Very high |
| 85% | 10 kHz | Ultrasonic edge |
| 100% | 100 kHz | Ultrasonic |

## Performance Tips

1. **For stereo imaging**: Use XY Direct mode with Lissajous or Harmonic XY
2. **For musical pitch**: Use Mono Radius mode, control frot with A0
3. **For complex textures**: Try Superformula or Trochoid engines
4. **For rhythmic patterns**: Use Polygon or Rose with high N/k values
5. **For smooth tones**: Use Lissajous with simple alpha/beta ratios (1:1, 1:2, etc.)

## Troubleshooting

**No audio?**
- Check audio connections
- Verify Daisy Seed is powered
- Try different sonifier mode (rotate Encoder 2)

**Too quiet?**
- Increase A0 (frot) - higher frequencies are louder
- Try Mono Radius mode (often louder than XY Direct)

**Too loud/distorted?**
- Decrease A0
- Check for DC offset (filters should prevent this)

**Pitch too unstable?**
- Use Mono Radius mode for direct pitch control
- Use simple alpha/beta ratios in Lissajous (1, 2, 3, etc.)

**Visual doesn't match audio?**
- This is normal! Audio runs at 96 kHz, visual at 1 kHz
- They're perfectly correlated but not frame-synced

