# 7 Parametric Engines Implementation

## Architecture

Complete implementation of 7 parametric geometry engines with encoder switching and analog parameter control.

### Dual-Speed Architecture

The engines use **independent phase tracking** to decouple audio and visual processing speeds:

- **Audio Phase** (96 kHz): Runs at full `frot` frequency for accurate sonification
- **Visual Phase** (1 kHz): Runs at `frot / 100` frequency for clear shape visualization on plotter

This allows you to:
- **Hear** the shape at musical pitch (e.g., 440 Hz A4)
- **See** the shape drawing smoothly at 4.4 Hz (100x slower)

**Key Features:**
- Both phases use identical shape parameters (alpha, beta, aspect, etc.)
- Perfect shape synchronization between audio and visual
- Visual slowdown factor configurable in `platformio.ini` (default: 100x)
- No interference between audio and visual processing

## Engines (switchable via Encoder 1)

1. **Lissajous** - Classic XY Lissajous curves with alpha/beta ratios
2. **Harmonic XY** - Two-harmonic synthesis on X and Y axes
3. **Polygon** - Regular polygons with N sides and roundness control
4. **Rose Polar** - Polar rose curves with k petals and gamma acuity
5. **Trochoid** - Epitrochoid/Hypotrochoid with morphing
6. **Superellipse** - Lamé curves (circle to square morphing)
7. **Superformula** - Gielis superformula with complex morphologies

## Hardware Mapping

### Encoder 1 (Engine Selector)
- **Pin A**: D24
- **Pin B**: D25
- **Function**: Switch between 7 engines (rotary encoder)

### Encoder 2 (Sonifier Selector)
- **Pin A**: D26
- **Pin B**: D27
- **Function**: Switch between 2 sonifiers (XY Direct ↔ Mono Radius)

### Analog Inputs (Parameters A0-A7)

**A0 (P1)**: `frot` - Rotation frequency multiplier
- Range: 1x to 100000x (logarithmic)
- Base frequency: 1 Hz
- Controls global animation speed for all engines

**A1-A7 (P2-P8)**: Engine-specific parameters
- Each engine maps these differently according to technical specs
- All inputs are EMA-smoothed (40Hz cutoff) for zipper-free control

## Parameter Mapping by Engine

### 0. Lissajous
- P1: frot (speed multiplier)
- P2: alpha (1-16)
- P3: Aspect XY (0.25-4)
- P4: beta (1-16)
- P5: delta_phi (0-π)
- P6: detune (-0.05 to 0.05)
- P7: Q snap (0-1)
- P8: (not used)

### 1. Harmonic XY
- P1: frot (speed multiplier)
- P2: alpha (1-16)
- P3: Aspect XY (0.25-4)
- P4: beta (1-16)
- P5: A2/A1 ratio (0-1)
- P6: B2/B1 ratio (0-1)
- P7: phi_x - phi_y (0-2π)
- P8: detune

### 2. Polygon
- P1: frot (speed multiplier)
- P2: N sides (3-24)
- P3: Aspect XY (0.25-4)
- P4: p roundness (1-16, log)
- P5: teeth depth (0-1)
- P6: teeth density (1-32)
- P7: time-warp (0-0.5)
- P8: (not used)

### 3. Rose Polar
- P1: frot (speed multiplier)
- P2: k petals (1-24)
- P3: Aspect XY (0.25-4)
- P4: gamma acuity (0.5-4.0)
- P5: teeth depth (0-1)
- P6: teeth density (1-32)
- P7: time-warp lobes (0-0.5)
- P8: (not used)

### 4. Trochoid
- P1: frot (speed multiplier)
- P2: k ratio (0.5-16)
- P3: Aspect XY (0.25-4)
- P4: delta offset (0-2)
- P5: morph epi/hypo (-1 to +1)
- P6: Q snap (0-1)
- P7: teeth depth (0-1)
- P8: ratio-drift (0-0.3)

### 5. Superellipse
- P1: frot (speed multiplier)
- P2: n Lamé (0.3-16, log)
- P3: Aspect XY (0.25-4)
- P4: teeth depth (0-1)
- P5: teeth density (1-32)
- P6: time-warp (0-0.5)
- P7: jitter (0-0.3)
- P8: (not used)

### 6. Superformula
- P1: frot (speed multiplier)
- P2: m petals (1-24)
- P3: Aspect XY (0.25-4)
- P4: n1 (0.3-16, log)
- P5: n2 (0.3-16, log)
- P6: n3 (0.3-16, log)
- P7: teeth depth (0-1)
- P8: time-warp (0-0.5)

## Technical Details

### Coordinate System
- Engines output normalized coordinates: -1.0 to +1.0
- Mapped to screen coordinates: 4 to 715 (720x720 display with 4px margin)
- 1000 Hz update rate (1ms per coordinate pair)

### SPI Output
- **Clock**: 20 MHz
- **Mode**: SPI_MODE0, MSBFIRST
- **CS Pin**: D7 (PIN_SPI_SS)
- **Protocol**: Compatible with shared_protocol.h (PlotterPacket + MetadataPacket)

### Metadata
- Sent once on startup and when engine changes
- Contains engine_index (0-6) and sonifier_index (0)
- Uses 0xFFFF magic header for detection

### Parameter Smoothing
- All analog inputs use EMA filter (alpha = 0.05)
- Approximately 40Hz cutoff frequency
- Prevents zipper noise on parameter changes

## Files Created

### Include Files
- `DSPEngine.h` - Base class for all engines
- `LissajousEngine.h` - Lissajous implementation
- `HarmonicXYEngine.h` - Harmonic XY implementation
- `PolygonEngine.h` - Polygon implementation
- `RosePolarEngine.h` - Rose Polar implementation
- `TrochoideEngine.h` - Trochoid implementation
- `SuperellipseEngine.h` - Superellipse implementation
- `SuperformulaEngine.h` - Superformula implementation
- `EncoderController.h` - Rotary encoder handler
- `InputController.h` - Analog input with EMA filtering

### Source Files
- `main.cpp` - Main loop with engine switching and SPI output

## Usage

1. **Select Engine**: Rotate encoder 1 (D24/D25) to switch between 7 engines
2. **Adjust Speed**: A0 fader controls rotation speed (1x to 1000x logarithmic)
3. **Tune Parameters**: A1-A7 control engine-specific parameters
4. **Visual Output**: XY coordinates sent via SPI at 1000 Hz to display device

## Notes

- All engines are visual-only (no audio generation)
- Coordinate generation runs at 1 kHz in main loop
- Engine switching is instantaneous with metadata update
- Parameters update continuously with smooth transitions

