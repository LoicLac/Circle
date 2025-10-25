# Configuration Guide - Config.h

## Overview

**All system parameters are now centralized in `include/Config.h`**

This single file controls performance, visual, audio, and processing settings. No need to edit `platformio.ini` or scattered constants throughout the code.

---

## File Structure

```
include/Config.h
    ├── 1. PERFORMANCE SETTINGS
    ├── 2. VISUAL / SPI OUTPUT SETTINGS
    ├── 3. AUDIO / FREQUENCY RANGE SETTINGS
    ├── 4. AUDIO PROCESSING / EFFECTS SETTINGS
    ├── 5. HARDWARE / PIN CONFIGURATION
    ├── 6. SCREEN / COORDINATE MAPPING
    ├── 7. TIMING / BUFFER CONFIGURATION
    ├── 8. ENGINE CONFIGURATION
    ├── 9. PROTOCOL / COMMUNICATION
    ├── 10. PRESETS & QUICK CONFIGS
    └── 11. CALCULATED VALUES (auto-computed)
```

---

## Quick Start

### Option 1: Edit Individual Settings

Open `include/Config.h` and change specific values:

```cpp
#define FROT_MIN_OCTAVE 3      // Change min frequency
#define FROT_MAX_OCTAVE 13     // Change max frequency
#define MONO_RADIUS_STEREO_WIDTH 0.1f  // Adjust stereo width
```

### Option 2: Use a Preset

Uncomment ONE preset in section 10:

```cpp
// #define PRESET_BASS          // Bass/sub-bass optimized
// #define PRESET_MUSICAL       // Musical/melodic optimized
#define PRESET_ULTRASONIC       // High frequency (uncomment this one)
// #define PRESET_PERFORMANCE   // Low CPU usage
// #define PRESET_HIGH_QUALITY  // Maximum quality
```

---

## Section 1: Performance Settings

### ENABLE_OVERSAMPLING
**Controls:** 2× audio processing for anti-aliasing  
**Values:** 0 (disabled) or 1 (enabled)  
**Impact:** CPU usage (~40% difference)

```cpp
#define ENABLE_OVERSAMPLING 1  // Enable for best quality
```

### PARAM_SMOOTH_COEFF
**Controls:** Audio parameter smoothing speed  
**Range:** 0.0001 to 0.01  
**Lower:** Smoother, slower response  
**Higher:** Faster response, potential zipper noise

```cpp
#define PARAM_SMOOTH_COEFF 0.001f  // ~1ms smoothing
```

### ENABLE_SUPERFORMULA_CLAMP
**Controls:** Safety limits for Superformula engine  
**Values:** 0 (pure math) or 1 (safety clamp)

```cpp
#define ENABLE_SUPERFORMULA_CLAMP 0  // Disable for pure math
```

---

## Section 2: Visual / SPI Output

### VISUAL_SLOWDOWN_FACTOR
**Controls:** How much slower visual is than audio  
**Range:** 1 to 1000  
**Higher:** Slower, clearer visualization  
**Lower:** Faster, more audio-like

```cpp
#define VISUAL_SLOWDOWN_FACTOR 10  // 10× slower than audio
```

### SPI_SEND_INTERVAL_US
**Controls:** SPI packet transmission rate  
**Common values:**
- 1000 = 1 kHz (slow, low CPU)
- 500 = 2 kHz
- 250 = 4 kHz
- 125 = 8 kHz (fast, higher CPU)

```cpp
#define SPI_SEND_INTERVAL_US 125  // 8 kHz default
```

### SPI_MONITOR_DAC_OUTPUT
**Controls:** Default SPI source at startup  
**Values:** 0 (visual) or 1 (DAC monitor)

```cpp
#define SPI_MONITOR_DAC_OUTPUT 1  // Default to DAC monitor
```

---

## Section 3: Audio / Frequency Range

### FROT_MIN_OCTAVE / FROT_MAX_OCTAVE
**Controls:** Rotation frequency range  
**Octave reference:**

| Octave | Frequency | Use |
|--------|-----------|-----|
| -1 | 8.18 Hz | LFO |
| 0 | 16.35 Hz | Sub-bass |
| 1 | 32.70 Hz | Bass |
| 3 | 130.81 Hz | Low-mid |
| 5 | 523.25 Hz | High |
| 7 | 2093 Hz | Treble |
| 9 | 8372 Hz | Near ultrasonic |
| 11 | 33488 Hz | Ultrasonic |
| 13 | 133952 Hz | Extreme ultrasonic |

**Examples:**
```cpp
// Wide range (10 octaves)
#define FROT_MIN_OCTAVE 3
#define FROT_MAX_OCTAVE 13

// Musical range (6 octaves)
#define FROT_MIN_OCTAVE 2
#define FROT_MAX_OCTAVE 8

// Bass-focused (5 octaves)
#define FROT_MIN_OCTAVE 0
#define FROT_MAX_OCTAVE 5
```

### MIN_OUTPUT_GAIN / MAX_OUTPUT_GAIN
**Controls:** Master output gain range (P8)  
**Range:** 0.0 to 10.0 (typical 0.1 to 5.0)

```cpp
#define MIN_OUTPUT_GAIN 0.1f   // 10% minimum
#define MAX_OUTPUT_GAIN 5.0f   // 500% maximum
```

---

## Section 4: Audio Processing / Effects

### WAVEFOLDER_QUALITY
**Controls:** Wavefolder algorithm quality  
**Values:**
- 0 = Simple/Fast (hard folds, CPU-efficient)
- 1 = Smooth (balanced, musical)
- 2 = Sinusoidal (analog-style, warmest)

```cpp
#define WAVEFOLDER_QUALITY 2  // Analog-style default
```

### MONO_RADIUS_STEREO_WIDTH
**Controls:** Haas effect stereo width  
**Range:** 0.0 to 1.0  
**Values:**
- 0.0 = Pure mono
- 0.1 = Subtle width (~2ms)
- 0.5 = Medium width (~10ms)
- 1.0 = Maximum width (~20ms)

```cpp
#define MONO_RADIUS_STEREO_WIDTH 0.1f  // Subtle width
```

---

## Section 5: Hardware / Pin Configuration

**Generally don't change these unless hardware differs**

```cpp
#define ENCODER_1_PIN_A 24  // Engine selector
#define ENCODER_1_PIN_B 25
#define ENCODER_2_PIN_A 26  // Sonifier selector
#define ENCODER_2_PIN_B 27
#define MODE_SWITCH_BUTTON 28  // SPI source toggle
```

---

## Section 6: Screen / Coordinate Mapping

**For different display resolutions:**

```cpp
// 720x720 display (default)
#define SCREEN_MIN 4
#define SCREEN_MAX 715
#define SCREEN_CENTER_X 360
#define SCREEN_CENTER_Y 360

// 1024x768 display (example)
#define SCREEN_MIN 0
#define SCREEN_MAX 1023
#define SCREEN_CENTER_X 512
#define SCREEN_CENTER_Y 384
```

---

## Section 7: Timing / Buffer Configuration

### DC_BLOCK_FREQ_HZ
**Controls:** DC blocking highpass frequency  
**Typical:** 5 Hz (removes DC drift)

```cpp
#define DC_BLOCK_FREQ_HZ 5.0f
```

### BUTTON_DEBOUNCE_MS
**Controls:** Button press debounce time  
**Typical:** 200ms

```cpp
#define BUTTON_DEBOUNCE_MS 200
```

---

## Section 10: Presets (Quick Configs)

Uncomment ONE preset to quickly configure the system:

### PRESET_BASS
**Optimized for:** Deep bass, kick drums, rumble  
**Changes:**
- Frequency: C0-C5 (16 Hz - 523 Hz)
- Visual slowdown: 20× (slower visualization)

### PRESET_MUSICAL
**Optimized for:** Melodic synthesis, musical performance  
**Changes:**
- Frequency: C2-C8 (65 Hz - 4.2 kHz)
- Wavefolder: Smooth/musical

### PRESET_ULTRASONIC
**Optimized for:** High frequencies, special effects  
**Changes:**
- Frequency: C5-C11 (523 Hz - 33 kHz)
- Visual slowdown: 5× (faster visualization)

### PRESET_PERFORMANCE
**Optimized for:** Low CPU usage, efficiency  
**Changes:**
- Oversampling: Disabled
- SPI rate: 1 kHz (slower)
- Wavefolder: Fast/simple

### PRESET_HIGH_QUALITY
**Optimized for:** Maximum audio quality  
**Changes:**
- Oversampling: Enabled
- Wavefolder: Analog-style
- Extra smooth parameters

---

## Override from platformio.ini

You can still override individual settings in `platformio.ini`:

```ini
build_flags = 
    -DHAL_SDRAM_MODULE_ENABLED
    -DFROT_MIN_OCTAVE=2    ; Override Config.h setting
    -DFROT_MAX_OCTAVE=10   ; Override Config.h setting
```

**platformio.ini overrides take precedence over Config.h**

---

## Common Configuration Scenarios

### Scenario 1: "I want more bass range"
**Edit in Config.h:**
```cpp
#define FROT_MIN_OCTAVE 0   // Start at C0 (16 Hz)
#define FROT_MAX_OCTAVE 6   // End at C6 (1046 Hz)
```

### Scenario 2: "I want faster visual updates"
**Edit in Config.h:**
```cpp
#define VISUAL_SLOWDOWN_FACTOR 5    // 5× slower (was 10×)
#define SPI_SEND_INTERVAL_US 250    // 4 kHz (was 125µs/8kHz)
```

### Scenario 3: "I want to save CPU"
**Use preset:**
```cpp
#define PRESET_PERFORMANCE  // Uncomment this line
```

### Scenario 4: "I want narrower stereo"
**Edit in Config.h:**
```cpp
#define MONO_RADIUS_STEREO_WIDTH 0.05f  // Very subtle
```

### Scenario 5: "I want more aggressive wavefolder"
**Edit in Config.h:**
```cpp
#define WAVEFOLDER_QUALITY 0  // Fast/hard folds
```

---

## Tips

1. **Start with defaults** - They're well-tested
2. **Use presets** - Quick starting points for specific use cases
3. **One setting at a time** - Change incrementally to understand impact
4. **Comment your changes** - Add notes for why you changed something
5. **Backup Config.h** - Save your favorite configurations

---

## Summary

✅ **One file** - All configuration in `include/Config.h`  
✅ **Well organized** - 11 clear sections  
✅ **Documented** - Every setting explained  
✅ **Presets** - Quick configs for common scenarios  
✅ **Override-able** - platformio.ini can still override  
✅ **Maintainable** - Easy to version control and share

**Edit `include/Config.h` to configure your CIRCLE system!**


