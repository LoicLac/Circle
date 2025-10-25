# Dual-Speed Architecture Implementation

## Overview

The CIRCLE project implements a **dual-speed architecture** that decouples audio sonification from visual display, allowing:
- **Audio**: Full-speed sonification at `frot` frequency (e.g., 440 Hz)
- **Visual**: Slow-motion visualization at `frot/100` frequency (e.g., 4.4 Hz)

This solves the problem of plotters being too fast to observe shape formation while maintaining accurate musical pitch in the audio output.

## Technical Implementation

### Core Concept: Independent Phase Tracking

Each engine maintains **two separate phase accumulators**:

```cpp
class DSPEngine {
protected:
    float audio_phase_ = 0.0f;           // Advances at full frot speed
    float visual_phase_ = 0.0f;          // Advances at frot/100 speed
    float audio_phase_increment_ = 0.0f;
    float visual_phase_increment_ = 0.0f;
};
```

### Phase Increment Calculation

```cpp
void UpdatePhaseIncrements() {
    // Audio: full speed at 96 kHz
    audio_phase_increment_ = 2.0f * M_PI * freq_hz_ / 96000.0f;
    
    // Visual: 1 kHz sample rate with 100x slowdown
    visual_phase_increment_ = 2.0f * M_PI * freq_hz_ / (1000.0f * VISUAL_SLOWDOWN_FACTOR);
}
```

### Processing Methods

#### ProcessAudio() - Full Speed
```cpp
PhysicsPoint ProcessAudio() {
    PhysicsPoint p = CalculatePoint(audio_phase_);  // Calculate at current audio phase
    AdvancePhase(audio_phase_, audio_phase_increment_);  // Advance audio phase
    return p;
}
```

Called by: `AudioCallback()` at 96 kHz

#### ProcessVisual() - Slow Speed
```cpp
PhysicsPoint ProcessVisual() {
    PhysicsPoint p = CalculatePoint(visual_phase_);  // Calculate at current visual phase
    AdvancePhase(visual_phase_, visual_phase_increment_);  // Advance visual phase
    return p;
}
```

Called by: `loop()` SPI section at 1 kHz

#### CalculatePoint() - Pure Calculation
```cpp
virtual PhysicsPoint CalculatePoint(float phase) = 0;
```

Pure virtual function implemented by each engine. Takes phase as parameter, returns XY coordinates. **No side effects** - does not modify any state.

## Example: Lissajous Engine

### Before (Single Phase)
```cpp
PhysicsPoint Process() override {
    point.x = sinf(alpha_ * phase_);
    point.y = sinf(beta_ * phase_ + delta_phi_);
    AdvancePhase();  // Single phase advance
    return point;
}
```

### After (Dual Phase)
```cpp
PhysicsPoint CalculatePoint(float phase) override {
    PhysicsPoint point;
    point.x = sinf(alpha_ * phase);  // Use parameter
    point.y = sinf(beta_ * phase + delta_phi_);
    return point;  // No phase advance
}
```

Base class handles phase management via `ProcessAudio()` and `ProcessVisual()`.

## Configuration

### Build Flag (platformio.ini)
```ini
build_flags = 
    -DVISUAL_SLOWDOWN_FACTOR=100  # Visual runs 100x slower than audio
```

### Fallback Default (DSPEngine.h)
```cpp
#ifndef VISUAL_SLOWDOWN_FACTOR
#define VISUAL_SLOWDOWN_FACTOR 100
#endif
```

## Practical Example

### Setup
- **frot**: 440 Hz (A4 musical note)
- **Visual slowdown**: 100x

### Audio Path (96 kHz)
```
Sample rate: 96,000 Hz
Phase increment: 2π × 440 / 96000 = 0.0288 rad/sample
Frequency: 440 Hz (A4 tone)
One complete rotation: 96000 / 440 = 218 samples
```

Result: **You hear a 440 Hz tone**

### Visual Path (1 kHz)
```
Sample rate: 1,000 Hz
Slowdown factor: 100
Effective frequency: 440 / 100 = 4.4 Hz
Phase increment: 2π × 4.4 / 1000 = 0.0276 rad/sample
One complete rotation: 1000 / 4.4 = 227 samples = 227 ms
```

Result: **You see the shape complete one rotation every 227 ms** (4.4 rotations per second)

## Benefits

### 1. Musical Pitch Control
- Audio frequency matches `frot` exactly
- Perfect for 1V/octave CV control
- Mono Radius mode gives direct pitch: `frot = heard frequency`

### 2. Visual Clarity
- Slow enough to observe shape formation
- Still smooth at 1 kHz update rate
- Easy to tune (change VISUAL_SLOWDOWN_FACTOR: 50x, 100x, 200x)

### 3. Perfect Synchronization
- Both audio and visual use **same shape parameters** (alpha, beta, aspect, etc.)
- No drift - completely independent phases
- Parameter changes affect both instantly

### 4. Efficient Implementation
- Single engine instance (minimal memory)
- Pure calculation function (`CalculatePoint`) shared by both
- No mutex/locking needed - no race conditions

## Frequency Examples

| frot | Audio Heard | Visual Rotation Rate | Visual Period |
|------|-------------|---------------------|---------------|
| 32.7 Hz | C1 (32.7 Hz) | 0.327 Hz | 3.06 s |
| 65.4 Hz | C2 (65.4 Hz) | 0.654 Hz | 1.53 s |
| 130.8 Hz | C3 (130.8 Hz) | 1.308 Hz | 764 ms |
| 261.6 Hz | C4 (middle C) | 2.616 Hz | 382 ms |
| 440 Hz | A4 (concert pitch) | 4.4 Hz | 227 ms |
| 880 Hz | A5 | 8.8 Hz | 114 ms |
| 1000 Hz | B5 | 10 Hz | 100 ms |

## Tuning Visual Speed

Edit `platformio.ini`:

```ini
# Slower visual (easier to see details)
-DVISUAL_SLOWDOWN_FACTOR=200  # 200x slower

# Faster visual (more dynamic)
-DVISUAL_SLOWDOWN_FACTOR=50   # 50x slower

# Default
-DVISUAL_SLOWDOWN_FACTOR=100  # 100x slower
```

## Code Changes Summary

### Modified Files
1. **platformio.ini** - Added `VISUAL_SLOWDOWN_FACTOR=100`
2. **DSPEngine.h** - Added dual phases, `ProcessAudio/ProcessVisual`, `CalculatePoint(phase)` pure virtual
3. **All 7 engines** - Renamed `Process()` → `CalculatePoint(float phase)`
4. **main.cpp** - Audio uses `ProcessAudio()`, SPI uses `ProcessVisual()`
5. **Documentation** - Updated to explain dual-speed architecture

### Key Design Decisions
- **Phase as parameter**: `CalculatePoint(float phase)` prevents confusion
- **Base class handles timing**: Engines only implement pure math
- **Build-time configuration**: Easy to experiment with slowdown factors
- **Backward compatible**: `Process()` alias still available

## Testing Recommendations

1. **Verify audio pitch**: Use Mono Radius mode, set frot to 440 Hz, confirm A4 tone
2. **Verify visual speed**: Observe plotter, one rotation should take ~227 ms at 440 Hz
3. **Test parameter sync**: Change alpha/beta, confirm audio and visual both update
4. **Test all engines**: Verify each engine's CalculatePoint() implementation
5. **Test slowdown factors**: Try 50x, 100x, 200x to find optimal viewing speed

## Future Enhancements

Potential additions:
- Runtime visual speed control (via encoder or CV input)
- Phase synchronization trigger (reset both phases simultaneously)
- Visual pause/freeze (stop visual phase, continue audio)
- Independent parameter control for visual vs audio

