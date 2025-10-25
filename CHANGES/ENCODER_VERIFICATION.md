# Encoder Cycling Verification

## Encoder 2: Sonifier + Saturation (6 States)

### Current Configuration
- **Initialized with**: `max_value = 6` (line 198 in main.cpp)
- **Cycle range**: 0 → 1 → 2 → 3 → 4 → 5 → 0 (wraps at 6)
- **Total combinations**: 2 sonifiers × 3 saturations = 6 states

### Complete State Table

| Encoder | Sonifier      | Saturation | Calculation               | Audio Behavior                    |
|---------|---------------|------------|---------------------------|-----------------------------------|
| 0       | XY_DIRECT     | NONE       | 0/3=0, 0%3=0              | L=X, R=Y, hard clip ±1.0         |
| 1       | XY_DIRECT     | SOFT       | 1/3=0, 1%3=1              | L=X, R=Y, tanh(x*1.2)            |
| 2       | XY_DIRECT     | TUBE       | 2/3=0, 2%3=2              | L=X, R=Y, asymmetric overdrive   |
| 3       | MONO_RADIUS   | NONE       | 3/3=1, 3%3=0              | L=R=radius, hard clip ±1.0       |
| 4       | MONO_RADIUS   | SOFT       | 4/3=1, 4%3=1              | L=R=radius, tanh(x*1.2)          |
| 5       | MONO_RADIUS   | TUBE       | 5/3=1, 5%3=2              | L=R=radius, asymmetric overdrive |

### Code Logic Verification

```cpp
// Line 246-253 in main.cpp
uint8_t mode_index = encoder_sonifier.GetCurrentEngine();
mode_index = mode_index % 6;  // Safety wrap to 6 states

// Map to sonifier + saturation combination
current_output_mode.sonifier = (SonifierMode)(mode_index / 3);
current_output_mode.saturation = (SaturationMode)(mode_index % 3);
```

**Division by 3**: Maps to sonifier (0=XY_DIRECT, 1=MONO_RADIUS)  
**Modulo 3**: Maps to saturation (0=NONE, 1=SOFT, 2=TUBE)

### EncoderController Wrap Logic

```cpp
// EncoderController.h line 28-29
if (current_engine_ >= max_value_) current_engine_ = 0;
```

✓ **Wraps correctly**: When value reaches 6, resets to 0

### AudioCallback Implementation

#### Sonifier Selection (lines 156-167)
```cpp
switch(current_output_mode.sonifier) {
    case SONIFIER_XY_DIRECT:     // 0: Stereo spatial
        left = point.x;
        right = point.y;
        break;
        
    case SONIFIER_MONO_RADIUS:   // 1: Mono pitch
        float radius = sqrtf(point.x * point.x + point.y * point.y);
        left = right = radius;
        break;
}
```

#### Saturation Application (line 178-179, calls line 132-143)
```cpp
out[0][i] = ApplySaturation(left, current_output_mode.saturation);
out[1][i] = ApplySaturation(right, current_output_mode.saturation);

// ApplySaturation function:
switch(mode) {
    case SATURATION_SOFT:  // tanh-based, odd harmonics
        return CircleSoftClip(x);
    case SATURATION_TUBE:  // asymmetric, even harmonics
        return CircleTubeOverdrive(x);
    default:  // SATURATION_NONE: hard clip
        return constrain(x, -1.0f, 1.0f);
}
```

## Verification Results

### ✓ All 6 States Are Properly Defined
- **Enum values**: Sonifier (0,1), Saturation (0,1,2) - all present
- **Encoder range**: 0-5 (6 positions) - correct
- **Mapping logic**: Division + modulo - mathematically correct
- **Wrap behavior**: >= 6 → 0 - correct

### ✓ All Code Paths Are Implemented
- **XY_DIRECT**: Implemented in AudioCallback (lines 157-159)
- **MONO_RADIUS**: Implemented in AudioCallback (lines 162-165)
- **SATURATION_NONE**: Implemented in ApplySaturation (lines 138-141)
- **SATURATION_SOFT**: Implemented in ApplySaturation (line 134-135)
- **SATURATION_TUBE**: Implemented in ApplySaturation (line 136-137)

### ✓ Metadata Tracking
- **Sonifier index sent via SPI**: line 307 (`meta_packet.sonifier_index`)
- **Metadata reset on change**: line 260 (`metadata_sent = false`)
- **DC filter reset on change**: lines 256-257

## Testing Checklist

To manually verify on hardware:

1. **Power on**: Should start at state 0 (XY_DIRECT + SOFT by default, line 110)
2. **Rotate encoder 2 clockwise 6 times**: Should cycle through all 6 states and return to 0
3. **Rotate encoder 2 counter-clockwise**: Should decrement correctly (5→4→3→2→1→0→5)
4. **Listen for sonic differences**:
   - States 0-2: Stereo spatial movement (XY varies)
   - States 3-5: Mono pitch (identical L/R)
   - State 0,3: Clean (hard clip)
   - State 1,4: Warm saturation (tanh)
   - State 2,5: Tube warmth (asymmetric)

## Issues Found

### ⚠️ Initial State Mismatch

**Problem**: Encoder initializes to 0, but output mode defaults to state 1

```cpp
// Line 110: Default initialization
OutputMode current_output_mode = {SONIFIER_XY_DIRECT, SATURATION_SOFT};  // State 1

// Line 60 in EncoderController.h: Encoder starts at 0
uint8_t current_engine_ = 0;  // State 0
```

**Expected behavior**: Encoder 0 → XY_DIRECT + NONE  
**Actual behavior**: Encoder 0 → XY_DIRECT + SOFT (until first encoder turn)

**Impact**: On power-up, the audio output doesn't match the encoder position until the user rotates the encoder for the first time.

### Recommended Fix

Change line 110 in main.cpp:
```cpp
// OLD:
OutputMode current_output_mode = {SONIFIER_XY_DIRECT, SATURATION_SOFT};

// NEW:
OutputMode current_output_mode = {SONIFIER_XY_DIRECT, SATURATION_NONE};
```

This ensures encoder position 0 matches the initial audio output state.

## Conclusion

✅ **All 6 encoder states are correctly implemented**
- Encoder cycling: Correct (0→5→0 wrap)
- Sonifier mapping: Correct (div 3)
- Saturation mapping: Correct (mod 3)
- Code paths: All present
- Metadata: Properly tracked

⚠️ **Minor issue found**: Initial state mismatch (easy fix above)

