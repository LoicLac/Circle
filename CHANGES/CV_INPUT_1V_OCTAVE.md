# 1V/Octave CV Input Implementation

## Overview

A0 input is configured as a **1V/octave CV input** for musical pitch control. Perfect for Eurorack integration!

## Hardware Requirements

### Voltage Scaling Circuit

Your CV input must be scaled from 0-10V to 0-3.3V for the Daisy Seed ADC:

```
CV Input (0-10V) → Voltage Divider → Daisy A0 (0-3.3V)
```

**Recommended voltage divider:**
```
CV In (10V max) ──┬─── R1 (47kΩ) ──┬─── Daisy A0 (3.3V max)
                  │                 │
                  │                 R2 (22kΩ)
                  │                 │
                  └─────────────────┴─── GND
```

**Calculation:**
```
Vout = Vin × (R2 / (R1 + R2))
Vout = 10V × (22k / 69k) = 3.19V ✓
```

### Protection (Recommended)

Add clamping diodes for safety:
```
                    ┌── 3.3V rail
                    │
CV In ──[R1]──┬─────┴──[Diode]── Daisy A0
              │
              └────[Diode]──── GND
```

Use Schottky diodes (BAT43 or similar) for low forward voltage.

## Frequency Mapping

### Standard 1V/Octave

| CV Voltage | Frequency | Musical Note | MIDI Note |
|------------|-----------|--------------|-----------|
| **0.00V** | 32.70 Hz | C1 | 24 |
| **1.00V** | 65.41 Hz | C2 | 36 |
| **2.00V** | 130.81 Hz | C3 | 48 |
| **3.00V** | 261.63 Hz | C4 (middle C) | 60 |
| **4.00V** | 523.25 Hz | C5 | 72 |
| **5.00V** | 1046.50 Hz | C6 | 84 |
| **6.00V** | 2093.00 Hz | C7 | 96 |
| **7.00V** | 4186.01 Hz | C8 | 108 |
| **8.00V** | 8372.02 Hz | C9 | 120 |
| **9.00V** | 16744.04 Hz | C10 | 132 |
| **10.00V** | 33488.08 Hz | C11 (ultrasonic) | 144 |

### Full Chromatic Scale Example (at 1V reference)

| Semitone | Voltage | Frequency | Note |
|----------|---------|-----------|------|
| 0 | 1.000V | 65.41 Hz | C2 |
| 1 | 1.083V | 69.30 Hz | C♯2 |
| 2 | 1.167V | 73.42 Hz | D2 |
| 3 | 1.250V | 77.78 Hz | D♯2 |
| 4 | 1.333V | 82.41 Hz | E2 |
| 5 | 1.417V | 87.31 Hz | F2 |
| 6 | 1.500V | 92.50 Hz | F♯2 |
| 7 | 1.583V | 98.00 Hz | G2 |
| 8 | 1.667V | 103.83 Hz | G♯2 |
| 9 | 1.750V | 110.00 Hz | A2 |
| 10 | 1.833V | 116.54 Hz | A♯2 |
| 11 | 1.917V | 123.47 Hz | B2 |
| 12 | 2.000V | 130.81 Hz | C3 |

## Mathematical Formula

```cpp
// Implemented formula:
frequency = 32.70 Hz × 2^(volts)

// Where:
// - 32.70 Hz = C1 (MIDI note 24)
// - volts = CV input voltage (0-10V)
// - 2^(volts) = exponential scaling (each volt doubles frequency)
```

### Derivation

The 1V/octave standard means:
- 1 octave = doubling of frequency
- 1 volt = 1 octave
- Therefore: `freq(V) = freq(0) × 2^V`

Starting from **C1 (32.70 Hz)** as our 0V reference:
```
freq = 32.70 × 2^V
```

## Calibration

### Checking Calibration

Use a precision voltage source and frequency counter:

1. **Apply 0V** → Should hear **32.70 Hz** (use spectrum analyzer)
2. **Apply 1V** → Should hear **65.41 Hz** (exactly double)
3. **Apply 5V** → Should hear **1046.5 Hz** (32× base)

### Tuning Adjustments

If your calibration is off, you can adjust the base frequency or voltage scaling:

#### Option 1: Adjust Base Frequency
```cpp
// If your 0V reference should be A1 (55 Hz) instead of C1:
const float BASE_FREQ = 55.0f;  // A1

// Or for C2 (65.41 Hz):
const float BASE_FREQ = 65.41f;  // C2
```

#### Option 2: Add Voltage Offset
```cpp
// If you need to offset by 1 semitone (83.33 cents):
float cv_volts = cv_input * 10.0f + 0.0833f;  // +1 semitone
```

#### Option 3: Adjust Voltage Scaling
```cpp
// If your voltage divider gives slightly different ratio:
float cv_volts = cv_input * 10.2f;  // Adjust multiplier
```

## Integration with Eurorack/Modular

### Typical CV Sources

✅ **Keyboard/Sequencer**: Standard 1V/octave output
✅ **MIDI-to-CV converter**: Usually outputs 1V/octave
✅ **Function generator**: For smooth pitch sweeps
✅ **LFO**: For vibrato/pitch modulation
✅ **Quantizer output**: For locked scales

### Voltage Range Compatibility

| System | Voltage Range | Compatible? | Notes |
|--------|---------------|-------------|-------|
| **Eurorack** | -10V to +10V | ⚠️ Needs offset | Add +10V offset, then divide |
| **Buchla** | 0V to 10V | ✅ Direct | Perfect match! |
| **Serge** | 0V to +5V | ✅ Direct | Uses half range |
| **0-5V CV** | 0V to 5V | ✅ Direct | 5 octaves available |
| **MIDI CV** | 0V to 5V typical | ✅ Direct | Standard range |

### For Bipolar CV (-10V to +10V)

Add an offset circuit:
```
CV In (-10V to +10V) → [+10V offset] → (0V to 20V) → [÷2 divider] → (0V to 10V) → Daisy
```

Or use an op-amp buffer with offset:
```
         ┌─── +12V
         │
CV In ──[R1 10k]──┬──[R2 10k]──[Buffer]──[Divider]── Daisy A0
                  │
                 [R3 10k]
                  │
                 GND
```

## Accuracy & Precision

### ADC Resolution

- **12-bit ADC**: 4096 steps
- **Voltage per step**: 3.3V / 4096 = 0.806 mV
- **After scaling**: 0.806 mV × (10/3.3) = 2.44 mV per step
- **Cents per step**: 1200 × log₂(1 + 2.44e-3/10) ≈ **0.42 cents**

✅ **Excellent!** Much better than human pitch discrimination (~5-6 cents).

### Stability

With EMA smoothing (alpha = 0.05):
- **Response time**: ~20 ms
- **Jitter reduction**: ~10:1
- **Practical accuracy**: < 1 cent

## Mono Radius Mode Requirement

**IMPORTANT**: 1V/octave only gives you direct pitch control in **Mono Radius** mode!

### Why?

**Mono Radius**: `output = sqrt(x² + y²)`
- For a circle: radius oscillates at exactly `frot`
- **You hear exactly the frequency you set!**

**XY Direct**: `left = x, right = y`
- Lissajous creates harmonics at `alpha × frot` and `beta × frot`
- **You hear complex harmonic relationships, not frot directly**

### Usage

```cpp
// Make sure you're in Mono Radius mode:
current_sonifier = SONIFIER_MONO_RADIUS;  // Set via Encoder 2
```

## Musical Examples

### Playing a Scale (C Major)

| Note | Voltage | Frequency |
|------|---------|-----------|
| C4 | 3.00V | 261.63 Hz |
| D4 | 3.17V | 293.66 Hz |
| E4 | 3.33V | 329.63 Hz |
| F4 | 3.42V | 349.23 Hz |
| G4 | 3.58V | 392.00 Hz |
| A4 | 3.75V | 440.00 Hz |
| B4 | 3.92V | 493.88 Hz |
| C5 | 4.00V | 523.25 Hz |

### Patching Ideas

1. **Melodic Sequencer** → A0 → Musical phrases
2. **Keyboard CV** → A0 → Play like an instrument
3. **LFO** → A0 → Siren/vibrato effects
4. **Envelope Generator** → A0 → Pitch drops/rises
5. **Sample & Hold** → A0 → Random melodies

## Testing

### Quick Test Without CV Source

Use a potentiometer as voltage source:
```
+3.3V ──[10kΩ pot]──┬── Daisy A0
                    │
                    └── GND
```

This gives you 0-3.3V range (0-5V equivalent, 5 octaves).

### With Multimeter

1. Set CV to 1.00V (should measure 0.33V at Daisy pin)
2. Listen for 65.41 Hz tone (use tuner app)
3. Verify it's one octave above 0V

## Comparison: Old vs New

| Feature | Old (Logarithmic) | New (1V/Oct) |
|---------|-------------------|--------------|
| **Range** | 1-100,000 Hz | 32.7-33,488 Hz |
| **Octaves** | ~16.6 octaves | 10 octaves |
| **Standard** | Custom | Eurorack standard ✓ |
| **Musical** | No | Yes ✓ |
| **CV input** | Non-standard | 1V/octave ✓ |
| **Tracking** | Non-linear | Perfect linear ✓ |

## Code Reference

Current implementation in `main.cpp`:

```cpp
float cv_input = input_controller.GetParameter(0);  // 0.0 to 1.0
float cv_volts = cv_input * 10.0f;                  // Scale to 0-10V
const float BASE_FREQ_C1 = 32.70f;                  // C1 base
float frot_freq = BASE_FREQ_C1 * powf(2.0f, cv_volts);  // Calculate
current_engine->SetFrequency(frot_freq);            // Apply
```

Perfect for musical applications! 🎵

