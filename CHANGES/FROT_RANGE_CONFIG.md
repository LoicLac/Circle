# frot Frequency Range Configuration

## Overview

The rotation frequency (frot) range is now fully configurable via `platformio.ini` using octave notation.

---

## Configuration

Edit `platformio.ini`:

```ini
-DFROT_MIN_OCTAVE=1  ; Minimum octave
-DFROT_MAX_OCTAVE=9  ; Maximum octave
```

---

## How It Works

### Formula
```
MIN_FREQ = 32.70 × 2^(MIN_OCTAVE - 1)
MAX_FREQ = 32.70 × 2^(MAX_OCTAVE - 1)
OCTAVE_RANGE = MAX_OCTAVE - MIN_OCTAVE

frot = MIN_FREQ × 2^(pot_position × OCTAVE_RANGE)
```

### Example (Default: C1 to C9)
```
MIN_OCTAVE = 1
MAX_OCTAVE = 9
OCTAVE_RANGE = 8

MIN_FREQ = 32.70 × 2^0 = 32.70 Hz
MAX_FREQ = 32.70 × 2^8 = 8,372 Hz

At pot = 0%: 32.70 Hz (C1)
At pot = 50%: 185.0 Hz (F#3)
At pot = 100%: 8,372 Hz (C9)
```

---

## Octave Reference Table

| Octave Number | Note | Frequency (Hz) | Use Case |
|---------------|------|----------------|----------|
| -1 | C-1 | 8.18 | Sub-bass rumble |
| 0 | C0 | 16.35 | Extreme sub-bass |
| 1 | C1 | 32.70 | Bass |
| 2 | C2 | 65.41 | Low bass |
| 3 | C3 | 130.81 | Low |
| 4 | C4 | 261.63 | Middle C |
| 5 | C5 | 523.25 | High |
| 6 | C6 | 1046.50 | Very high |
| 7 | C7 | 2093.00 | Treble |
| 8 | C8 | 4186.01 | Very treble |
| 9 | C9 | 8372.02 | Near ultrasonic |
| 10 | C10 | 16744.04 | Ultrasonic |
| 11 | C11 | 33488.08 | Ultrasonic |

---

## Preset Configurations

### 1. Bass/Sub-bass Range (5 octaves)
**Best for:** Deep bass, kick drums, rumble

```ini
-DFROT_MIN_OCTAVE=0   ; C0 = 16.35 Hz
-DFROT_MAX_OCTAVE=5   ; C5 = 523.25 Hz
```

**Range:** 16.35 Hz - 523.25 Hz

---

### 2. Musical Range (8 octaves) ⭐ DEFAULT
**Best for:** General synthesis, melodic content

```ini
-DFROT_MIN_OCTAVE=1   ; C1 = 32.70 Hz
-DFROT_MAX_OCTAVE=9   ; C9 = 8,372 Hz
```

**Range:** 32.70 Hz - 8,372 Hz

---

### 3. Mid-High Range (6 octaves)
**Best for:** Leads, pads, melodic synthesis

```ini
-DFROT_MIN_OCTAVE=2   ; C2 = 65.41 Hz
-DFROT_MAX_OCTAVE=8   ; C8 = 4,186 Hz
```

**Range:** 65.41 Hz - 4,186 Hz

---

### 4. Extended Range (10 octaves)
**Best for:** Full spectrum, ultrasonic effects

```ini
-DFROT_MIN_OCTAVE=1   ; C1 = 32.70 Hz
-DFROT_MAX_OCTAVE=11  ; C11 = 33,488 Hz
```

**Range:** 32.70 Hz - 33,488 Hz

---

### 5. Narrow Musical Range (4 octaves)
**Best for:** Precise melodic control

```ini
-DFROT_MIN_OCTAVE=3   ; C3 = 130.81 Hz
-DFROT_MAX_OCTAVE=7   ; C7 = 2,093 Hz
```

**Range:** 130.81 Hz - 2,093 Hz

---

### 6. LFO/Modulation Range (5 octaves)
**Best for:** Slow modulation, LFO rates

```ini
-DFROT_MIN_OCTAVE=-1  ; C-1 = 8.18 Hz
-DFROT_MAX_OCTAVE=4   ; C4 = 261.63 Hz
```

**Range:** 8.18 Hz - 261.63 Hz

---

## Calculation Examples

### Example 1: C1 to C6 (5 octaves)
```ini
-DFROT_MIN_OCTAVE=1
-DFROT_MAX_OCTAVE=6
```

**Calculations:**
```
MIN_FREQ = 32.70 × 2^(1-1) = 32.70 × 1 = 32.70 Hz
OCTAVE_RANGE = 6 - 1 = 5

Pot at 0%:   32.70 × 2^(0.0 × 5) = 32.70 Hz (C1)
Pot at 25%:  32.70 × 2^(0.25 × 5) = 77.78 Hz (D#2)
Pot at 50%:  32.70 × 2^(0.5 × 5) = 185.00 Hz (F#3)
Pot at 75%:  32.70 × 2^(0.75 × 5) = 440.00 Hz (A4)
Pot at 100%: 32.70 × 2^(1.0 × 5) = 1046.50 Hz (C6)
```

---

### Example 2: C3 to C8 (5 octaves)
```ini
-DFROT_MIN_OCTAVE=3
-DFROT_MAX_OCTAVE=8
```

**Calculations:**
```
MIN_FREQ = 32.70 × 2^(3-1) = 32.70 × 4 = 130.81 Hz
OCTAVE_RANGE = 8 - 3 = 5

Pot at 0%:   130.81 Hz (C3)
Pot at 50%:  740.00 Hz (F#5)
Pot at 100%: 4186.01 Hz (C8)
```

---

## Pot Position to Frequency Table (C1-C9 default)

| Pot % | Voltage (5V) | Frequency | Note |
|-------|-------------|-----------|------|
| 0% | 0.0V | 32.70 Hz | C1 |
| 12.5% | 0.625V | 46.25 Hz | F#1 |
| 25% | 1.25V | 65.41 Hz | C2 |
| 37.5% | 1.875V | 92.50 Hz | F#2 |
| 50% | 2.5V | 130.81 Hz | C3 |
| 62.5% | 3.125V | 185.00 Hz | F#3 |
| 75% | 3.75V | 261.63 Hz | C4 |
| 87.5% | 4.375V | 370.00 Hz | F#4 |
| 100% | 5.0V | 8372.02 Hz | C9 |

---

## Technical Details

### ADC Resolution
- **12-bit**: 4096 steps (0-4095)
- **Per step at C1-C9**: ~2 Hz resolution at low end, ~4 Hz at high end
- **Cents per step**: ~1.2 cents (barely audible)

### Smoothing
- **Stage 1**: EMA filter (α=0.05, 40Hz cutoff)
- **Stage 2**: Engine interpolation (coeff=0.001)
- **Total latency**: ~70ms (smooth, musical)

### CPU Cost
- **powf() calculation**: ~50 cycles
- **Total**: < 0.1% CPU at main loop rate (~1kHz)

---

## Practical Guidelines

### Choose MIN_OCTAVE Based On:

| MIN_OCTAVE | Frequency | Best For |
|------------|-----------|----------|
| -1 (C-1) | 8.18 Hz | LFO rates, sub-bass |
| 0 (C0) | 16.35 Hz | Extreme sub-bass |
| 1 (C1) | 32.70 Hz | **Bass synthesis (recommended)** |
| 2 (C2) | 65.41 Hz | Low-mid synthesis |
| 3 (C3) | 130.81 Hz | Mid-range synthesis |

### Choose MAX_OCTAVE Based On:

| MAX_OCTAVE | Frequency | Best For |
|------------|-----------|----------|
| 6 (C6) | 1046 Hz | Limited high range |
| 7 (C7) | 2093 Hz | Musical synthesis |
| 8 (C8) | 4186 Hz | Extended high range |
| 9 (C9) | 8372 Hz | **Full spectrum (recommended)** |
| 10 (C10) | 16744 Hz | Near ultrasonic |
| 11 (C11) | 33488 Hz | Ultrasonic effects |

### Choose OCTAVE_RANGE (max - min) Based On:

| Range | Octaves | Character | Best For |
|-------|---------|-----------|----------|
| 3-4 | Narrow | Precise control | Melodic playing |
| 5-6 | Medium | Balanced | General synthesis |
| 7-8 | Wide | Full spectrum | **Versatile (recommended)** |
| 9-10 | Very wide | Extreme | Special effects |

---

## Troubleshooting

### Frequency Too Low at Max Pot
**Problem:** MAX_OCTAVE too low  
**Solution:** Increase MAX_OCTAVE (try 9 or 10)

### Frequency Too High at Min Pot
**Problem:** MIN_OCTAVE too high  
**Solution:** Decrease MIN_OCTAVE (try 1 or 0)

### Not Enough Control Resolution
**Problem:** OCTAVE_RANGE too wide  
**Solution:** Reduce range (e.g., 3-7 instead of 1-11)

### Too Narrow Range
**Problem:** OCTAVE_RANGE too small  
**Solution:** Increase range (e.g., 1-9 instead of 3-6)

---

## Migration from Old Code

### Before (Fixed 10V Range)
```cpp
float cv_volts = cv_input * 10.0f;
float frot_freq = 32.70f * powf(2.0f, cv_volts);
// Fixed range: 32.70 Hz to 33,488 Hz
```

### After (Configurable Octaves)
```ini
-DFROT_MIN_OCTAVE=1
-DFROT_MAX_OCTAVE=9
```
```cpp
const float MIN_FREQ = 32.70f * powf(2.0f, (float)(FROT_MIN_OCTAVE - 1));
const float OCTAVE_RANGE = (float)(FROT_MAX_OCTAVE - FROT_MIN_OCTAVE);
float frot_freq = MIN_FREQ * powf(2.0f, cv_input * OCTAVE_RANGE);
// Configurable range via .ini
```

---

## Summary

✅ **Fully configurable** via `platformio.ini`  
✅ **Octave notation** (easy to understand)  
✅ **No code changes** needed for different ranges  
✅ **Default**: C1-C9 (8 octaves, 32.70 Hz - 8.4 kHz)  
✅ **Flexible**: From LFO rates to ultrasonic  
✅ **Musical**: 1V/octave compatible

**Recommended starting point:** MIN=1, MAX=9 (8 octaves, full musical range)

