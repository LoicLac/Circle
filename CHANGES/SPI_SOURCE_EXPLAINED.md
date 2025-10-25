# SPI Source Modes - Signal Chain Explanation

## Two Independent SPI Sources (Switchable via Button D28)

---

## Complete Signal Flow Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                    ENGINE (Lissajous, Rose, etc.)               │
│                 Generates PhysicsPoint {x, y}                   │
└────────────┬──────────────────────────────┬─────────────────────┘
             │                              │
             │                              │
    ┌────────▼────────┐            ┌────────▼──────────┐
    │  ProcessAudio() │            │  ProcessVisual()  │
    │   96 kHz rate   │            │  ~1 kHz rate      │
    │  (audio speed)  │            │ (slow/SLOWDOWN)   │
    └────────┬────────┘            └────────┬──────────┘
             │                              │
             │                              │
      ┌──────▼──────┐                       │
      │  RAW point  │                       │
      │  {x, y}     │◄──────────────────────┼──────────┐
      └──────┬──────┘                       │          │
             │                              │          │
  ╔══════════▼═══════════╗                  │          │
  ║ SPI CAPTURE POINT 1  ║                  │          │
  ║ (DAC Monitor Mode)   ║                  │          │
  ║ Stores: dac_output_x ║                  │          │
  ║         dac_output_y ║                  │          │
  ╚══════════════════════╝                  │          │
             │                              │          │
             │                              │          │
      ┌──────▼────────────────┐             │          │
      │   Sonification        │             │          │
      │   (XY / Mono Radius)  │             │          │
      └──────┬────────────────┘             │          │
             │                              │          │
      ┌──────▼────────────────┐             │          │
      │   DC Blocking Filter  │             │          │
      │   (5 Hz highpass)     │             │          │
      └──────┬────────────────┘             │          │
             │                              │          │
      ┌──────▼────────────────┐             │          │
      │   Output Gain (P8)    │             │          │
      │   (0.1x to 5.0x)      │             │          │
      └──────┬────────────────┘             │          │
             │                              │          │
      ┌──────▼────────────────┐             │          │
      │   Saturation/         │             │          │
      │   Wavefolder          │             │          │
      │   (Soft/Fold/None)    │             │          │
      └──────┬────────────────┘             │          │
             │                              │          │
      ┌──────▼────────────────┐             │          │
      │   DAC OUTPUT          │             │          │
      │   (Audio jack)        │             │          │
      │   Left/Right channels │             │          │
      └───────────────────────┘             │          │
                                            │          │
                              ╔═════════════▼══════════▼═══════╗
                              ║    SPI OUTPUT (D28 Switch)     ║
                              ║                                ║
                              ║  MODE 0: Visual Source   ───►  ║
                              ║  (ProcessVisual, slow)         ║
                              ║                                ║
                              ║  MODE 1: DAC Monitor     ───►  ║
                              ║  (Sampled raw audio point)     ║
                              ╚════════════════════════════════╝
                                            │
                                            │
                                     ┌──────▼──────┐
                                     │ SPI Packet  │
                                     │  4-8 kHz    │
                                     │  {x, y}     │
                                     └─────────────┘
```

---

## Two SPI Sources in Detail

### 🔵 MODE 0: Visual Source (Default)
**Button State:** Not pressed  
**Source Function:** `current_engine->ProcessVisual()`

**Location in chain:**
- **Independent generation** - does NOT sample audio path
- Runs at slow visual rate (audio freq / VISUAL_SLOWDOWN_FACTOR)
- Generates fresh coordinates at SPI packet rate (1-8 kHz)

**What you see:**
- ✅ Clean, slow geometric shapes
- ✅ Clear visualization of engine output
- ✅ No audio processing artifacts
- ✅ Perfect for plotting/display

**Signal path:**
```
Engine → ProcessVisual() → [RAW x,y] → SPI Output
         (slow rate)        (±1.0)
```

---

### 🟢 MODE 1: DAC Monitor Source
**Button State:** D28 pressed (toggles mode)  
**Source Function:** Reads `dac_output_x/y` volatile variables

**Location in chain:**
- **Sampled from audio callback** at 96 kHz
- Capture point: Line 293-294 in `main.cpp`
- **AFTER** all audio processing (sonification, DC block, gain, wavefolder) ⭐
- SPI reads latest value at configured rate (1-8 kHz)

**What you see:**
- ✅ Fast, dense audio-rate movement
- ✅ EXACT DAC output (fully processed audio)
- ✅ Shows sonification effects (XY Direct vs Mono Radius)
- ✅ Shows gain (P8) effects
- ✅ Shows wavefolder/saturation effects

**Signal path:**
```
Engine → ProcessAudio() → Sonify → DC Block → Gain → Wavefold → [DAC out] → Captured
         (96 kHz)                                                  (±1.0)         ↓
                                                                          dac_output_x/y
                                                                                 ↓
                                                                           SPI Output
                                                                       (sampled at 1-8 kHz)
```

---

## Key Differences

| Aspect | MODE 0: Visual | MODE 1: DAC Monitor |
|--------|---------------|---------------------|
| **Source** | Independent `ProcessVisual()` | Samples audio callback |
| **Rate** | Slow (frot / SLOWDOWN) | Fast (96 kHz sampled) |
| **Generation** | Fresh per SPI packet | Captured from audio |
| **Speed** | Slow, clear shapes | Fast, dense points |
| **Use case** | Plotting, displays | Audio debugging |

---

## What Each Mode Does NOT Show

### MODE 0 (Visual) does NOT show:
- ❌ Audio processing chain
- ❌ Sonification (XY Direct / Mono Radius)
- ❌ DC blocking filter
- ❌ Output gain (P8)
- ❌ Saturation/Wavefolder

### MODE 1 (DAC Monitor) SHOWS EVERYTHING ✅
- ✅ Sonification (XY Direct / Mono Radius)  
- ✅ DC blocking filter  
- ✅ Output gain (P8)  
- ✅ Saturation/Wavefolder  
- ✅ **Exact DAC output** (what you hear!)

**Important:** MODE 1 now shows the ACTUAL DAC output after all processing!

---

## Code References

### Capture Point (Audio Callback - Line 293-294)
```cpp
void AudioCallback(float **in, float **out, size_t size) {
    for (size_t i = 0; i < size; i++) {
        PhysicsPoint point = current_engine->ProcessAudio();  // 96 kHz
        
        // ... apply sonification, DC block, gain, saturation ...
        
        out[0][i] = ApplySaturation(left, saturation);  // To DAC
        out[1][i] = ApplySaturation(right, saturation); // To DAC
        
        // ⭐ SPI CAPTURE POINT (AFTER all processing)
        dac_output_x = out[0][i];  // MODE 1: Left channel (fully processed)
        dac_output_y = out[1][i];  // MODE 1: Right channel (fully processed)
    }
}
```

### SPI Output Selection (Main Loop - Line 439-450)
```cpp
// Button on D28 switches between modes
if (spi_source_mode == SPI_SOURCE_DAC_MONITOR) {
    // MODE 1: Read captured audio coordinates
    point.x = dac_output_x;  // Sampled from audio @ 96 kHz
    point.y = dac_output_y;  // Sampled from audio @ 96 kHz
} else {
    // MODE 0: Generate fresh visual coordinates
    point = current_engine->ProcessVisual();  // Slow rate
}

// Both modes then map to screen coordinates and send via SPI
```

---

## Example Scenarios

### Scenario 1: Plotting a Circle (Visual Mode)
```
Settings: Visual Mode (D28 unpressed), 1 kHz SPI rate
Result: Perfect circle drawn at 1 Hz rotation
Why: ProcessVisual() generates 1000 points/second at slow visual rate
```

### Scenario 2: Monitoring Fast Audio (DAC Monitor Mode)
```
Settings: DAC Monitor Mode (D28 pressed), 8 kHz SPI rate
Result: Dense, fast-moving points showing audio-rate movement
Why: Sampling 96 kHz audio output at 8 kHz (every 12th sample)
```

### Scenario 3: With Wavefolder Engaged
```
Audio Output: Heavily folded, distorted waveform
SPI Visual Mode: Clean geometric shape (no wavefolder)
SPI DAC Monitor Mode: Folded, distorted shape (matches audio!)
Why: DAC Monitor captures AFTER all processing
```

---

## Summary Table

| Feature | Visual Mode | DAC Monitor Mode |
|---------|------------|------------------|
| **Speed** | Slow, clear | Fast, dense |
| **Source** | ProcessVisual() | ProcessAudio() sampled |
| **Generation Rate** | SPI rate (1-8 kHz) | 96 kHz (sampled) |
| **Visual Rate** | frot / SLOWDOWN | Full audio rate |
| **CPU Cost** | Low | Very low (just reads) |
| **Best For** | Plotting, displays | Audio visualization |
| **Shows Processing** | ❌ No | ✅ Yes (all effects) |
| **Switch Method** | Button D28 | Button D28 |

---

## Bottom Line

The two SPI sources show different things:
- **Visual:** Raw engine geometry, independent slow generation for clear shapes
- **DAC Monitor:** **ACTUAL DAC OUTPUT** - fully processed audio including sonification, gain, and wavefolder

**MODE 1 (DAC Monitor) now shows exactly what you hear from the audio output!**

