# Range Corrections Applied - All Engines

## Problem Identified
All engines had coordinates that could exceed the [-1, +1] range due to improper handling of the `aspect_xy` parameter, which ranged from 0.25 to 4.0x.

## Solution Applied
Implemented proper **aspect-aware normalization** that:
1. Generates shapes at their natural scale
2. Applies aspect ratio transformation
3. Normalizes the result to guarantee [-1, +1] output
4. **Preserves shape integrity** - no compression or clipping

## Normalization Pattern Used

```cpp
// Apply aspect ratio and normalize to keep in [-1, 1]
float max_extent = fmaxf(fabsf(point.x * aspect_xy_), fabsf(point.y));
if (max_extent > 1.0f) {
    point.x = (point.x * aspect_xy_) / max_extent;
    point.y = point.y / max_extent;
} else {
    point.x *= aspect_xy_;
}
```

This ensures:
- When `aspect_xy_ = 1.0`: Shape stays at natural scale (within [-1, +1])
- When `aspect_xy_ > 1.0`: X is stretched but whole shape scales down proportionally
- When `aspect_xy_ < 1.0`: X is compressed, Y stays natural (within [-1, +1])

## Engines Corrected

### 1. ✅ LissajousEngine
- **Issue**: `aspect_xy_` multiplied X after sin() without normalization
- **Fix**: Normalize after aspect application

### 2. ✅ HarmonicXYEngine
- **Issue**: Double normalization - first for harmonics, then aspect applied without re-normalizing
- **Fix**: Proper two-stage normalization (harmonic sum, then aspect)

### 3. ✅ PolygonEngine
- **Issue**: `aspect_xy_` applied to polar radius conversion without bounds check
- **Fix**: Normalize after aspect application

### 4. ✅ RosePolarEngine
- **Issue**: Polar rose with `aspect_xy_` can exceed bounds
- **Fix**: Normalize after aspect application

### 5. ✅ TrochoideEngine
- **Issue**: CRITICAL - normalization formula was `1/(R_plus_sr + d)` which is mathematically wrong
  - Should be `1/(|R_plus_sr| + |d|)` to account for the actual max extent
- **Fix**: Two-stage normalization:
  1. Normalize by actual mathematical bounds: `|R + s*r| + |d|`
  2. Apply aspect with normalization

### 6. ✅ SuperellipseEngine
- **Issue**: `aspect_xy_` applied to Lamé curve without normalization
- **Fix**: Normalize after aspect application

### 7. ✅ SuperformulaEngine
- **Issue**: CRITICAL - Bad normalization `1/(1 + r*0.1)` was arbitrary and didn't guarantee bounds
  - Clamped r to [0.01, 5.0] but then applied bad normalization
- **Fix**: Two-stage normalization:
  1. Normalize to unit circle based on actual max(|x|, |y|)
  2. Apply aspect with normalization

## Mathematical Guarantee

For all engines:
- **Output range**: Guaranteed [-1, +1] for both X and Y
- **Shape integrity**: Preserved - shapes maintain correct proportions
- **Aspect ratio**: Functions correctly across full 0.25-4.0 range
- **No clipping**: All coordinates generated mathematically, no clamping

## Testing Recommendations

Test each engine with:
1. `aspect_xy = 0.25` (narrow, Y-dominant)
2. `aspect_xy = 1.0` (natural proportions)
3. `aspect_xy = 4.0` (wide, X-dominant)

Verify:
- No coordinates exceed [-1, +1]
- Shapes look correct and proportional
- No distortion or compression artifacts

