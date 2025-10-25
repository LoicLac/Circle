# ADC Range Analysis & Fixes

## Problem Report
User reports not getting full parameter range, specifically for "Aspect XY" parameter.

## ADC Signal Chain Analysis

### 1. ADC Reading (InputController.h)
```cpp
int raw = analogRead(A0 + i);                // Read ADC (should be 0-4095 for 12-bit)
float normalized = raw / ADC_RESOLUTION;     // Normalize to 0.0-1.0
```

**Current Config.h Setting:**
```cpp
#define ADC_RESOLUTION 4095.0f  // 12-bit ADC (0-4095)
```

**Issue Found #1: Integer Division Risk**
- `analogRead()` returns `int` (0-4095)
- Division by `4095.0f` (float) should work correctly
- At ADC = 4095: `4095 / 4095.0f = 1.0` ✓
- At ADC = 2048: `2048 / 4095.0f = 0.500122` ✓

**However**, the actual ADC range on Daisy Seed might not reach 4095 due to:
- Reference voltage tolerances
- Input impedance/loading
- ADC non-linearity at endpoints

**Recommendation:** Change to `4096.0f` to account for the fact that 12-bit ADC has 4096 discrete levels (0-4095).

### 2. EMA Filtering
```cpp
value_ = alpha_ * input + (1.0f - alpha_) * value_;
```
- Current alpha = 0.01 (very smooth, 99% of previous value)
- This should NOT limit range, just smooth transitions
- ✓ No issue here

### 3. Parameter Mapping - EXPONENTIAL_CENTERED

**Current Formula (ParameterMap.h):**
```cpp
case ParamScale::EXPONENTIAL_CENTERED:
    return powf(def.max_value, (normalized - 0.5f) * 2.0f);
```

**For Aspect XY: min=0.25, max=4.0, default=1.0**

- At normalized = 0.0: `pow(4.0, -1.0) = 0.25` ✓
- At normalized = 0.5: `pow(4.0, 0.0) = 1.0` ✓  
- At normalized = 1.0: `pow(4.0, 1.0) = 4.0` ✓

**Mathematical Analysis:**
This formula works ONLY when:
1. `max_value = 1 / min_value` (reciprocal relationship)
2. Default value is exactly 1.0 (center point)

For Aspect XY: max=4.0, min=0.25 → 4.0 = 1/0.25 ✓ (works by luck)

**However**, this is NOT a general-purpose formula! It will fail for other ranges.

**Better Formula:**
```cpp
// Maps 0.0→min, 0.5→1.0, 1.0→max for any min/max pair
// Uses geometric mean: center = sqrt(min * max)
float exponent = (normalized - 0.5f) * 2.0f;  // -1 to +1
float center = sqrtf(def.min_value * def.max_value);
return center * powf(def.max_value / center, exponent);
```

## Root Cause Analysis

### Likely Issue: ADC Not Reaching Full Range

**Test Values:**
- If pot at 100% gives ADC = 4000 (not 4095), then:
  - `4000 / 4095.0f = 0.9768`
  - For Aspect XY: `pow(4.0, 0.4768) = 1.96` instead of 4.0
  - **Missing 2× range on high end!**

**Solutions:**
1. **Hardware:** Check if pots are actually going to full 3.3V at maximum
2. **Software:** Use adaptive calibration or adjust ADC_RESOLUTION
3. **Math:** Change to `ADC_RESOLUTION = 4096.0f` for better range utilization

### Additional Issues Found

**Issue #2: DC Block Filter Frequency**
```cpp
dc_block_left.Init(96000.0f, 5.0f, true);   // line 313 main.cpp
```
But Config.h says:
```cpp
#define DC_BLOCK_FREQ_HZ 20.0f
```
**main.cpp is hardcoded to 5 Hz, not using Config.h!**

**Issue #3: analogRead() Resolution Not Set**
Daisy Seed might default to 10-bit mode (0-1023) unless explicitly configured!

**Missing from setup():**
```cpp
analogReadResolution(12);  // Force 12-bit ADC mode
```

## Recommended Fixes

### Fix #1: Set ADC Resolution Explicitly
```cpp
// In setup(), BEFORE input_controller.Init():
analogReadResolution(12);  // Force 12-bit (0-4095)
```

### Fix #2: Change ADC_RESOLUTION to 4096.0f
```cpp
#define ADC_RESOLUTION 4096.0f  // 12-bit ADC (4096 levels: 0-4095)
```
This ensures full pot travel reaches normalized = 1.0

### Fix #3: Fix DC Block Filter to Use Config.h
```cpp
dc_block_left.Init(96000.0f, DC_BLOCK_FREQ_HZ, true);
dc_block_right.Init(96000.0f, DC_BLOCK_FREQ_HZ, true);
```

### Fix #4: Improve EXPONENTIAL_CENTERED Formula
Make it work for ANY min/max pair, not just reciprocal ranges.

## Testing Checklist
- [ ] Verify analogRead() returns values up to 4095
- [ ] Test Aspect XY at pot minimum → should be 0.25
- [ ] Test Aspect XY at pot center → should be 1.0
- [ ] Test Aspect XY at pot maximum → should be 4.0
- [ ] Test other EXPONENTIAL_CENTERED parameters (P3 in other engines)
- [ ] Verify DC block uses 20 Hz from Config.h

## Implementation Priority
1. **CRITICAL**: Add `analogReadResolution(12)` in setup()
2. **HIGH**: Change `ADC_RESOLUTION` to 4096.0f
3. **HIGH**: Fix DC block hardcoded frequency
4. **MEDIUM**: Improve EXPONENTIAL_CENTERED formula for robustness


