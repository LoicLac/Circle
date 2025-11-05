# Standardized Normalization Implementation Guide

## Key Principle: Scale 2D Shape Magnitude, Not Components

### For Polar-Based Engines (Superformula, Rose, etc.)
Scale the **radius** before converting to x,y:
```cpp
float r = calculate_radius();
r *= SCALE_FACTOR;  // Scale radius BEFORE x,y conversion
point.x = r * cosf(phase);
point.y = r * sinf(phase);
```

### For Direct XY Engines (Harmonic, EFS, Trochoid)
Scale the **2D vector magnitude**:
```cpp
float x = calculate_x();
float y = calculate_y();
float mag = sqrtf(x*x + y*y);
float scaled_mag = mag * SCALE_FACTOR;
if (mag > 0.0f) {
    float scale = scaled_mag / mag;
    point.x = x * scale;
    point.y = y * scale;
}
```

## Example: SuperformulaEngine

### Before (with optional clamping):
```cpp
float r = powf(powf(cos_term, n2_) + powf(sin_term, n3_), -1.0f / n1_);

#if ENABLE_SUPERFORMULA_CLAMP
    r = Constrain(r, 0.01f, 5.0f);  // Prevent extreme values
#endif

point.x = r * cosf(phase);
point.y = r * sinf(phase);
```

### After (pure scaling):
```cpp
// In header file:
static constexpr float SUPERFORMULA_SCALE_FACTOR = 0.2f;

// In CalculatePoint():
float r = powf(powf(cos_term, n2_) + powf(sin_term, n3_), -1.0f / n1_);

// Apply compile-time scale factor for consistent amplitude
r *= SUPERFORMULA_SCALE_FACTOR;

point.x = r * cosf(phase);
point.y = r * sinf(phase);
```

## Implementation Steps for Each Engine

1. **Add scale factor constant** to each engine header:
   ```cpp
   static constexpr float ENGINENAME_SCALE_FACTOR = X.Xf;
   ```

2. **Remove existing normalization/clamping** from CalculatePoint()

3. **Apply pure multiplication** at equation output:
   ```cpp
   result *= ENGINENAME_SCALE_FACTOR;
   ```

4. **Keep XY balance separate** (applied after scaling)

## Benefits

- **Preserves mathematical purity**: No clamping distorts the shape
- **Compile-time optimization**: Scale factor is constant
- **Easy tuning**: Single value to adjust per equation
- **Consistent approach**: All engines follow same pattern
- **No runtime overhead**: Simple multiplication

## Testing

After implementation, verify:
1. Output amplitude remains reasonable (~0.1 to 1.0 range)
2. Shape characteristics preserved
3. No clipping or distortion
4. Smooth parameter transitions
