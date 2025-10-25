# frot Specification - 5V Range with 12-bit ADC

## Changes Summary

✅ **Voltage range**: 0-10V → **0-5V** (5 octaves instead of 10)  
✅ **ADC resolution**: 10-bit (1023) → **12-bit (4095)**  
✅ **Engine clamping**: Removed from all 5 engines

---

## New frot Range

**Input:** 0-5V (1V/octave standard)  
**Output:** 32.70 Hz to 1046.5 Hz (C1 to C6)  
**Range:** 5 octaves (musical range)

---

## Calculation

### Formula
```
frot = 32.70 × 2^(volts)

Where volts = (ADC / 4095) × 5.0
```

### Step-by-Step
```
1. ADC reads 12-bit value (0-4095)
2. Normalize: normalized = ADC / 4095.0  →  0.0 to 1.0
3. EMA smoothing: α = 0.05 (40 Hz cutoff)
4. Scale to voltage: volts = normalized × 5.0  →  0.0 to 5.0V
5. Exponential mapping: frot = 32.70 × 2^volts  →  32.70 to 1046.5 Hz
```

---

## Musical Reference Table

| Voltage | ADC Value | Frequency | Note | Octave |
|---------|-----------|-----------|------|--------|
| 0.0V | 0 | 32.70 Hz | C1 | Sub-bass |
| 0.5V | 410 | 46.25 Hz | F#1 | Bass |
| 1.0V | 819 | 65.41 Hz | C2 | Bass |
| 1.5V | 1229 | 92.50 Hz | F#2 | Low |
| 2.0V | 1638 | 130.81 Hz | C3 | Low |
| 2.5V | 2048 | 185.00 Hz | F#3 | Mid-low |
| 3.0V | 2458 | 261.63 Hz | C4 (middle C) | Mid |
| 3.5V | 2867 | 370.00 Hz | F#4 | Mid-high |
| 4.0V | 3277 | 523.25 Hz | C5 | High |
| 4.5V | 3686 | 739.99 Hz | F#5 | Very high |
| 5.0V | 4095 | 1046.50 Hz | C6 | Treble |

---

## ADC Resolution Improvement

### Before (10-bit)
- **Steps**: 1024 (0-1023)
- **Voltage per step**: 5V / 1024 = **4.88 mV**
- **Frequency resolution at C4**: ~0.76 Hz
- **Cents per step**: ~5.0 cents (audible)

### After (12-bit)
- **Steps**: 4096 (0-4095)
- **Voltage per step**: 5V / 4096 = **1.22 mV**
- **Frequency resolution at C4**: ~0.19 Hz
- **Cents per step**: ~1.2 cents (barely audible)

**Improvement:** 4× better resolution, smoother pitch control

---

## Frequency Range by Semitone

Full 5-octave chromatic scale:

| Note | Voltage | Frequency (Hz) |
|------|---------|----------------|
| C1 | 0.00V | 32.70 |
| C#1 | 0.08V | 34.65 |
| D1 | 0.17V | 36.71 |
| D#1 | 0.25V | 38.89 |
| E1 | 0.33V | 41.20 |
| F1 | 0.42V | 43.65 |
| F#1 | 0.50V | 46.25 |
| G1 | 0.58V | 49.00 |
| G#1 | 0.67V | 51.91 |
| A1 | 0.75V | 55.00 |
| A#1 | 0.83V | 58.27 |
| B1 | 0.92V | 61.74 |
| **C2** | **1.00V** | **65.41** |
| ... | ... | ... |
| **C3** | **2.00V** | **130.81** |
| ... | ... | ... |
| **C4** (middle C) | **3.00V** | **261.63** |
| ... | ... | ... |
| **C5** | **4.00V** | **523.25** |
| ... | ... | ... |
| **C6** | **5.00V** | **1046.50** |

---

## Engine Behavior Changes

### Before
Each engine clamped frot independently:
```cpp
freq_hz_target_ = Constrain(freq_hz, 0.1f, 400.0f);
```
- **Problem**: Input range limited to 0.1-400 Hz regardless of CV input
- **Result**: High voltages wasted, inconsistent across engines

### After
Engines accept any frot value:
```cpp
freq_hz_target_ = freq_hz;  // No clamping - input decides range
```
- **Benefit**: Full 5-octave range available to all engines
- **Result**: CV input directly controls frequency without arbitrary limits

---

## Practical Voltage Mapping

### Eurorack Integration (with voltage divider)

If using standard Eurorack CV (0-10V), add a 2:1 divider:

```
CV In (0-10V) → [R1=10kΩ] → Node → [R2=10kΩ] → GND
                                ↓
                          Output (0-5V) → Daisy A0
```

**Result:** 10V Eurorack CV → 5V Daisy input

---

## Signal Chain

```
CV Input (0-5V analog)
      ↓
12-bit ADC (0-4095)
      ↓
Normalize (÷ 4095) → 0.0-1.0
      ↓
EMA Filter (α=0.05, 40Hz) ← Stage 1: Remove jitter
      ↓
Scale to volts (× 5.0) → 0.0-5.0V
      ↓
Exponential map (2^volts) → 32.70-1046.5 Hz
      ↓
SetFrequency() → freq_hz_target_
      ↓
Audio callback (96 kHz)
      ↓
Interpolation (coeff=0.001) ← Stage 2: Zipper-free
      ↓
freq_hz_ (smoothed)
      ↓
Phase increment
      ↓
ProcessAudio() / ProcessVisual()
```

---

## Smoothing Performance

### Two-Stage Smoothing

**Stage 1: Input EMA (α=0.05)**
- Removes ADC noise
- 40 Hz cutoff
- ~46ms settling time

**Stage 2: Engine Interpolation (coeff=0.001)**
- Prevents audio zippers
- ~24ms settling time
- Applies to all parameters

**Total latency:** ~70ms (smooth, musical)

---

## Musical Use Cases

### Bass/Sub-bass (0-2V)
- **Range**: 32.70-130.81 Hz (C1-C3)
- **Use**: Deep bass, kick drums, rumble
- **Character**: Physical, room-shaking

### Mid-range (2-4V)
- **Range**: 130.81-523.25 Hz (C3-C5)
- **Use**: Melodic content, leads, pads
- **Character**: Musical, expressive

### High/Treble (4-5V)
- **Range**: 523.25-1046.5 Hz (C5-C6)
- **Use**: Bright leads, bells, harmonics
- **Character**: Cutting, present

---

## Code Changes

### 1. Main Loop (src/main.cpp)
```cpp
// OLD
float cv_volts = cv_input * 10.0f;  // 0-10V

// NEW
float cv_volts = cv_input * 5.0f;   // 0-5V
```

### 2. Input Controller (include/InputController.h)
```cpp
// OLD
float normalized = raw / 1023.0f;  // 10-bit

// NEW
float normalized = raw / 4095.0f;  // 12-bit
```

### 3. All Engine Headers
```cpp
// OLD
void SetFrequency(float freq_hz) override {
    freq_hz_target_ = Constrain(freq_hz, 0.1f, 400.0f);
    UpdatePhaseIncrements();
}

// NEW
void SetFrequency(float freq_hz) override {
    freq_hz_target_ = freq_hz;  // No clamping
    UpdatePhaseIncrements();
}
```

**Files changed:**
- `LissajousEngine.h`
- `HarmonicXYEngine.h`
- `RosePolarEngine.h`
- `TrochoideEngine.h`
- `SuperformulaEngine.h`

---

## Verification

### Test Points

1. **0V input**: Should produce 32.70 Hz (C1)
2. **2.5V input**: Should produce 185.0 Hz (F#3)
3. **5V input**: Should produce 1046.5 Hz (C6)
4. **Sweep 0-5V**: Smooth pitch change, no jumps

### Expected Behavior

- ✅ Full 5-octave range accessible
- ✅ Smooth, zipper-free pitch changes
- ✅ Consistent across all 5 engines
- ✅ Musical 1V/octave tracking
- ✅ 4× better resolution than before

---

## Summary

**Range:** 32.70 Hz - 1046.5 Hz (5 octaves, C1-C6)  
**ADC:** 12-bit (4095 steps)  
**Resolution:** 1.2 cents per step at C4  
**Clamping:** None (input decides full range)  
**Musical:** Perfect for melodic/harmonic content  
**Compatible:** Standard 1V/octave CV protocol

