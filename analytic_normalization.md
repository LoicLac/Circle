# Analytic Normalization Analysis

## Normalization Principles

1. **2D Shape Scaling**: Scale the magnitude of the 2D vector, not x,y components separately
2. **Centered Output**: Ensure output is balanced around origin (-1 to 1), not (0 to x)
3. **Shape Preservation**: Maintain exact mathematical relationships

## Engine Categories

### Polar-Based Engines (scale radius before x,y conversion)
- SuperformulaEngine, SuperformulaCascadeEngine, RosePolarEngine

### Direct XY Engines (scale 2D vector magnitude)
- HarmonicXYEngine, EFSEngine, TrochoideEngine

### Iterative Attractors (adaptive normalization)
- DeJongAttractorEngine, LorenzAttractorEngine

## Current Scaling/Normalization Methods

| Engine | Method | Location | Description | Pure Output Range |
|--------|--------|----------|-------------|------------------|
| **DeJongAttractorEngine** | Adaptive norm tracking | Base class | `1.0f / norm_tracker` | sin/cos: `[-2, 2]` |
| **LorenzAttractorEngine** | Adaptive norm tracking | Base class | `1.0f / norm_tracker` | Unbounded (chaotic) |
| **EFSEngine** | Harmonic sum | Line 61-62, 76-77 | `1.0f / sum_levels` | `[-1, 1]` normalized |
| **SuperformulaCascadeEngine** | Radius clamp | Line 66 | `Constrain(radius, 0.0f, 8.0f)` | `[0, 8]` clamped |
| **TrochoideEngine** | Optional autonorm | Line 59-67 | `1.0f / (|R_plus_sr| + |d|)` (disabled) | Variable with params |
| **RosePolarEngine** | None | - | Raw polar output | `[-1, 1]` theoretical |
| **SuperformulaEngine** | Optional clamp | Line 59-64 | `Constrain(r, 0.01f, 5.0f)` (disabled) | `[0, ∞)` theoretical |
| **HarmonicXYEngine** | Amplitude norm | Line 59 | `1.0f / (1.0f + max(amp_x2, amp_y2))` | `[-1, 1]` normalized |

## Base Class Normalization (All Engines)

- **IterativeAttractorEngine**: Safety clamping at `±500.0f` (ITERATIVE_MAX_COORD)
- **DSPEngine**: Optional adaptive normalizer (disabled by default)

## Proposed Standardization

Add compile-time `multiplyScaleFactor` constant to each engine header:

```cpp
// In each engine.h file
static constexpr float MULTIPLY_SCALE_FACTOR = X.Xf;
```

### Recommended Scale Factors

| Engine | Type | Factor | Rationale |
|--------|------|--------|-----------|
| **DeJongAttractorEngine** | Iterative | `0.5f` | Scale down typical `[-2, 2]` range |
| **LorenzAttractorEngine** | Iterative | `0.03f` | Scale down chaotic attractor (typical range ~30) |
| **EFSEngine** | Direct XY | `1.0f` | Already normalized, apply magnitude scaling |
| **SuperformulaCascadeEngine** | Polar | `0.125f` | Scale radius `[0, 8]` → `[0, 1]`, x,y auto-balanced via sin/cos |
| **TrochoideEngine** | Direct XY | `0.33f` | Scale 2D magnitude ~3 units (replaces autonorm) |
| **RosePolarEngine** | Polar | `1.0f` | Already balanced `[-1, 1]` via signed radius |
| **SuperformulaEngine** | Polar | `0.2f` | Scale radius `[0, 5]` → `[0, 1]`, x,y auto-balanced via sin/cos (replaces clamp) |
| **HarmonicXYEngine** | Direct XY | `1.0f` | Apply magnitude scaling to 2D vector (replaces norm_factor) |

**Note**: Polar engines naturally produce balanced output (-1 to 1) because `x = r*cos(θ)` and `y = r*sin(θ)` oscillate symmetrically around origin.

## Global Switch
A global on/off switch `ANALYTIC_NORMALIZATION_ENABLE` is available in `Config.h`.

## Implementation Strategy

### For Polar Engines (Superformula, Rose, etc.):
1. Calculate radius `r`
2. Apply scale: `r *= SCALE_FACTOR`
3. Convert to x,y: `x = r*cos(θ)`, `y = r*sin(θ)`
4. Apply XY balance for aspect ratio

### For Direct XY Engines (Harmonic, EFS, Trochoid):
1. Calculate raw x,y values
2. Compute magnitude: `mag = sqrt(x² + y²)`
3. Scale magnitude: `scaled_mag = mag * SCALE_FACTOR`
4. Apply to components: `x *= scaled_mag/mag`, `y *= scaled_mag/mag`
5. Apply XY balance for aspect ratio

### For Iterative Attractors:
- Keep adaptive normalization (required for stability)

This standardizes output amplitude control while maintaining equation purity and proper 2D shape scaling.
