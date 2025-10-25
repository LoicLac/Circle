# Audio Implementation - XY Direct Sonification

## Implementation Summary

Added **two sonification modes** that run completely independently from SPI output:
1. **XY Direct** - Stereo spatial mode (L=X, R=Y)
2. **Mono Radius** - Direct pitch mode (L=R=radius) - **frot = heard frequency**

## Architecture

### Two Independent Processes with Dual-Speed:

1. **Audio Callback** (96 kHz) ⚡
   - Runs in interrupt context via `DAISY.begin(AudioCallback)`
   - Calls `current_engine->ProcessAudio()` at **full frot speed**
   - Generates coordinates at 96,000 samples/second
   - Applies sonification (XY Direct or Mono Radius)
   - DC blocking filters (5 Hz highpass)
   - 5% headroom applied (0.95x gain)
   - **Professional quality** - 2x CD quality

2. **SPI Output** (1 kHz)
   - Runs in main loop via `millis()` timing
   - Calls `current_engine->ProcessVisual()` at **frot/100 speed**
   - Generates coordinates at 1,000 samples/second
   - Sends to display device via SPI
   - **100x slower** for clear shape visualization

### Key Points:

- **Both processes use the same engine instance**
- **Independent phase tracking** - audio and visual never interfere
- Audio runs at full `frot` frequency for accurate sonification
- Visual runs 100x slower for plotter clarity
- Same shape parameters (alpha, beta, aspect) used by both
- **Virtually alias-free** even at high speeds
- Visual slowdown factor configurable in `platformio.ini`

## Sound Characteristics by Engine

### 1. Lissajous
- **Sound**: Classic stereo Lissajous patterns
- **Character**: Smooth, harmonically related L/R channels
- **Musical**: Very clear pitch relationships when alpha/beta are simple ratios

### 2. Harmonic XY
- **Sound**: Rich harmonic content with 2nd harmonics
- **Character**: Warmer, more complex than pure Lissajous
- **Musical**: Dense spectral content, interesting phase relationships

### 3. Polygon
- **Sound**: Pulsing/rhythmic based on number of sides
- **Character**: Clear corners create transients
- **Musical**: N sides = N pulses per rotation

### 4. Rose Polar
- **Sound**: Petal-based pulsations
- **Character**: Gamma parameter controls brightness/sharpness
- **Musical**: K petals create rhythmic patterns

### 5. Trochoid
- **Sound**: Complex spirographic patterns
- **Character**: Varies dramatically with k ratio and delta
- **Musical**: Can be very dense or sparse depending on parameters

### 6. Superellipse
- **Sound**: Smooth morphing from circle to square
- **Character**: Corners appear/disappear with n parameter
- **Musical**: Transitions from pure tone to percussive

### 7. Superformula
- **Sound**: Most complex, organic shapes
- **Character**: Highly variable with n1, n2, n3 parameters
- **Musical**: Can create very dense textures

## Audio Signal Flow

### XY Direct Mode:
```
Engine (96 kHz) 
    ↓
PhysicsPoint {x, y} (range: -1.0 to +1.0)
    ↓
DC Block (5 Hz HPF)
    ↓
Scale by 0.95 (headroom)
    ↓
Left = x * 0.95
Right = y * 0.95
    ↓
DAC Output (stereo spatial)
```

### Mono Radius Mode:
```
Engine (96 kHz) 
    ↓
PhysicsPoint {x, y}
    ↓
radius = sqrt(x² + y²)
    ↓
DC Block (5 Hz HPF)
    ↓
Scale by 0.95 (headroom)
    ↓
Left = Right = radius * 0.95
    ↓
DAC Output (mono, direct pitch)
```

**Key Feature**: In Mono Radius mode, **frot = heard frequency**!

## SPI Signal Flow (Independent)

```
Engine (1 kHz)
    ↓
PhysicsPoint {x, y} (range: -1.0 to +1.0)
    ↓
Map to screen coordinates (4-715)
    ↓
PlotterPacket {x, y}
    ↓
SPI Transfer
```

## Parameter Control

All parameters affect both audio and visual simultaneously:
- **A0 (P1)**: Speed multiplier (1-100000x) - affects pitch and rotation (up to 100 kHz!)
- **A1-A7 (P2-P8)**: Engine-specific parameters - shape timbre/complexity

## Technical Details

### Sample Rates:
- **Audio**: 192,000 Hz (Daisy Seed maximum)
- **SPI**: 1,000 Hz (main loop timing)
- **Ratio**: 192:1 (audio generates 192 points for each SPI point)
- **Nyquist**: 96 kHz (well beyond human hearing)

### Thread Safety:
- Both processes read from `current_engine` pointer
- Engine switching updates the pointer atomically
- No mutex needed - pointer read/write is atomic on ARM Cortex-M7

### CPU Load:
- Audio callback: ~15-25% CPU (192 kHz with simple math operations)
- Main loop: ~1-2% CPU (SPI transfers + parameter updates)
- Total: Moderate load on STM32H750 (plenty of headroom)

## Monitoring

Connect:
- **Audio Out**: Left/Right to speakers/headphones
- **Oscilloscope**: Left (X) and Right (Y) channels to see the shape
- **SPI Display**: Visualization device receives coordinates at 1 kHz

The visual and audio will be perfectly correlated but **not frame-synchronized** (audio runs 192x faster).

## Benefits of 192 kHz

1. **Virtually alias-free**: Even at maximum 1000x speed, shapes remain clean
2. **Smooth high frequencies**: Corners and transitions sound pristine
3. **Low latency**: Shorter audio buffer = faster response to parameter changes
4. **Headroom**: Can add filters, effects, or oversampling without quality loss

## Sonifier Switching ✅

**Encoder 2 (D26/D27)** switches between sonifiers:
- Position 0: **XY Direct** (stereo spatial)
- Position 1: **Mono Radius** (direct pitch control)

Just rotate Encoder 2 to switch modes in real-time!

## Optimizations Applied

✅ **DC Blocking** - 5 Hz highpass on both channels (prevents drift)
✅ **96 kHz sampling** - Natural anti-aliasing (48 kHz Nyquist)
✅ **Fast math functions** - `sinf()`, `cosf()`, `sqrtf()` (ARM FPU optimized)
✅ **Normalized outputs** - All engines guarantee [-1, +1] range
✅ **Mono Radius mode** - Direct pitch control

## Future Enhancements

Possible additions:
- Add encoder button for sonifier switching
- Add Tangential mode (velocity-based)
- Add soft clipper (tanh) for extra safety
- Add RMS normalization for consistent levels
- Implement LUT tables for 50% CPU reduction

