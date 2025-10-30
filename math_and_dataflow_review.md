# CIRCLE Project: Mathematical Review & Dataflow Analysis

## System Architecture Overview

The CIRCLE project is a geometric shape-based audio synthesizer running on a Daisy Seed microcontroller. It generates complex waveforms by rotating through mathematical curves at audio rates (96 kHz), treating the X/Y coordinates as stereo audio signals.

## Mathematical Operations & Sound Translation

### 1. Shape Generation Engines

#### **Harmonic XY Engine (Lissajous Curves)**
```
x(theta) = A1*sin(alpha*theta) + A2*sin(2*alpha*theta + phi)
y(theta) = B1*sin(beta*theta) + B2*sin(2*beta*theta)
```
- **Sound Translation**: Creates complex harmonic relationships. When alpha/beta are integer ratios, produces harmonically related frequencies. Non-integer ratios create inharmonic/bell-like timbres.
- **Parameters**: 
  - `alpha, beta`: Frequency ratios (1-16) - control harmonic complexity
  - `A2/A1, B2/B1`: Second harmonic amplitudes - add overtones
  - `phi`: Phase difference - affects stereo image and timbre

#### **Rose Polar Engine**
```
r(theta) = sgn(cos(k*theta)) * |cos(k*theta)|^gamma
x(theta) = r*cos(theta)
y(theta) = r*sin(theta)
```
- **Sound Translation**: Creates petal-shaped amplitude modulation. The `k` parameter determines number of amplitude peaks per rotation, creating subharmonics when k < 1 or harmonics when k > 1.
- **Parameters**:
  - `k`: Petal count (1-24) - fundamental frequency multiplier
  - `gamma`: Petal sharpness (0.5-4) - controls harmonic brightness

#### **Trochoid Engine (Spirograph)**
```
x(theta) = (R + s*r)*cos(theta) - d*cos(k*theta)
y(theta) = (R + s*r)*sin(theta) - d*sin(k*theta)
```
- **Sound Translation**: Generates complex modulation patterns. The interaction between primary rotation and secondary gear creates sidebands and ring modulation-like effects.
- **Parameters**:
  - `k`: Gear ratio (0.1-32) - creates harmonic or inharmonic partials
  - `delta`: Pen offset - modulation depth
  - `s`: Morph (-1 to 1) - epitrochoid vs hypotrochoid

#### **Superformula Engine (Gielis)**
```
r(theta) = [|cos(m*theta/4)/a|^n2 + |sin(m*theta/4)/b|^n3]^(-1/n1)
```
- **Sound Translation**: Produces rich, evolving timbres. The non-linear exponents create complex harmonic spectra with formant-like resonances.
- **Parameters**:
  - `m`: Symmetry (1-24) - fundamental frequency multiplier
  - `n₁, n₂, n₃`: Shape exponents (0.3-16) - spectral complexity

### 2. Audio Processing Chain

#### **Phase Generation & Rotation**
- **Audio Rate**: Phase advances at `delta_theta = 2*pi*frot/96000` per sample
- **Visual Rate**: Phase advances at `delta_theta = 2*pi*frot/(1000*slowdown)` for display
- **Frequency Range**: C2 (130Hz) to C11 (133kHz) - from bass to ultrasonic

#### **Sonification Modes**

**XY Direct Mode:**
- Left Channel = x(theta)
- Right Channel = y(theta)
- Creates stereo field from shape geometry

**Mono Radius Mode:**
- Both Channels = sqrt(x^2 + y^2)
- Haas Effect: Right channel delayed 0-20ms for stereo width
- Converts 2D motion to amplitude modulation

#### **Signal Processing**

**DC Blocking (5Hz Highpass):**
```
y[n] = (1-alpha)*(y[n-1] + x[n] - x[n-1])
alpha = 1 - exp(-2*pi*5/96000)
```
Removes DC offset and sub-bass rumble.

**Saturation Modes:**

1. **Soft Clip**: `tanh(1.2x)` - Adds odd harmonics, warm compression
2. **Wavefolder** (3 variants):
   - Simple: Hard reflections at +/-0.9 threshold
   - Smooth: Polynomial-interpolated folds
   - Sinusoidal: `sin(1.5x*drive)` - Analog-style, rich harmonics

### 3. Parameter Control & Smoothing

**Parameter Smoothing (Zipper-free):**
```
param_smooth = param_current + 0.001*(param_target - param_current)
```
1ms smoothing at 96kHz prevents clicks during parameter changes.

**Input Processing:**
- 12-bit ADC (0-4095) -> normalized (0-1)
- EMA filtering: `alpha = 0.01` (~40Hz cutoff)
- Parameter mapping: Linear, Logarithmic, or Exponential curves

## Dataflow Diagram

```mermaid
flowchart TD
    %% Input Layer
    subgraph INPUT["Input Controllers"]
        P1[P1: Frequency<br/>C2-C11]
        P2[P2-P7: Engine<br/>Parameters]
        P8[P8: Output Gain<br/>0.1-10x]
        ENC1[Encoder 1:<br/>Engine Select]
        ENC2[Encoder 2:<br/>Output Mode]
        BTN[Button D28:<br/>SPI Source]
        
        P1 --> SMOOTH1[EMA Filter<br/>α=0.01]
        P2 --> SMOOTH2[EMA Filters<br/>α=0.01]
        P8 --> SMOOTH3[EMA Filter<br/>α=0.01]
    end
    
    %% Engine Selection
    ENC1 --> ENGSEL{Engine<br/>Selector}
    ENGSEL --> ENG1[Harmonic XY<br/>Lissajous]
    ENGSEL --> ENG2[Rose Polar<br/>Petals]
    ENGSEL --> ENG3[Trochoid<br/>Spirograph]
    ENGSEL --> ENG4[Superformula<br/>Gielis]
    
    %% Parameter Distribution
    SMOOTH1 --> |frot Hz| ENGINES
    SMOOTH2 --> |Mapped Values| ENGINES
    
    subgraph ENGINES["Active Engine (96kHz)"]
        PHASE[Phase Generator<br/>theta += 2pi*frot/96000]
        CALC[Shape Calculator<br/>x,y = f(theta)]
        INTERP[Parameter<br/>Interpolation<br/>tau=1ms]
        
        PHASE --> CALC
        INTERP --> CALC
    end
    
    ENG1 -.-> ENGINES
    ENG2 -.-> ENGINES
    ENG3 -.-> ENGINES
    ENG4 -.-> ENGINES
    
    %% Sonification
    CALC --> |x, y coords| SONIFY{Sonification<br/>Mode}
    
    ENC2 --> MODE[Output Mode<br/>6 combinations]
    MODE --> SONIFY
    MODE --> SATURATE
    
    SONIFY -->|XY Direct| XYMODE[L = x<br/>R = y]
    SONIFY -->|Mono Radius| RADMODE[L,R = sqrt(x^2+y^2)]
    
    RADMODE --> HAAS[Haas Delay<br/>0-20ms on R]
    
    %% Audio Processing
    XYMODE --> DCBLOCK1[DC Block L<br/>5Hz HP]
    XYMODE --> DCBLOCK2[DC Block R<br/>5Hz HP]
    HAAS --> DCBLOCK1
    HAAS --> DCBLOCK2
    
    DCBLOCK1 --> GAIN1[Gain L<br/>*0.1-10]
    DCBLOCK2 --> GAIN2[Gain R<br/>*0.1-10]
    
    SMOOTH3 --> |Gain| GAIN1
    SMOOTH3 --> |Gain| GAIN2
    
    %% Saturation
    GAIN1 --> SATURATE{Saturation<br/>Mode}
    GAIN2 --> SATURATE
    
    SATURATE -->|None| CLIP[Hard Clip<br/>+/-1.0]
    SATURATE -->|Soft| TANH[Soft Clip<br/>tanh(1.2x)]
    SATURATE -->|Wavefold| FOLD[Wavefolder<br/>3 variants]
    
    %% Output
    CLIP --> DAC[DAC Output<br/>96kHz Stereo]
    TANH --> DAC
    FOLD --> DAC
    
    %% Monitoring Branch
    DAC --> MONITOR[DAC Monitor<br/>Buffer]
    
    %% Visual Branch (1kHz)
    subgraph VISUAL["Visual Processing (1kHz)"]
        VPHASE[Visual Phase<br/>theta += 2pi*frot/1000*10]
        VCALC[Shape Calculator<br/>x,y = f(theta)]
        VPHASE --> VCALC
    end
    
    ENGINES -.-> |Same params| VISUAL
    
    %% SPI Output Selection
    BTN --> SPISEL{SPI Source<br/>Select}
    MONITOR --> |DAC Monitor| SPISEL
    VCALC --> |Visual| SPISEL
    
    SPISEL --> COORD[Coordinate<br/>Mapping<br/>[-1,1] to [4,715]]
    COORD --> SPI[SPI Output<br/>8kHz to Display]
    
    %% Legend
    style INPUT fill:#e1f5fe
    style ENGINES fill:#fff3e0
    style VISUAL fill:#f3e5f5
    style DAC fill:#c8e6c9
    style SPI fill:#ffecb3
```

## Key Mathematical Insights

### Frequency Domain Behavior

1. **Base Rotation (frot)**: Sets fundamental frequency (130Hz-133kHz)
2. **Shape Parameters**: Add harmonics, subharmonics, and sidebands
3. **Integer Ratios**: Create harmonic series (musical intervals)
4. **Non-Integer Ratios**: Generate inharmonic partials (metallic/bell tones)
5. **High-order Terms**: Add brightness and complexity to spectrum

### Amplitude Modulation

- Rose curves create rhythmic amplitude patterns
- Trochoids produce complex AM with multiple rates
- Superformula generates evolving envelope shapes

### Stereo Field

- XY mode: Shape geometry directly maps to stereo position
- Haas effect: Psychoacoustic stereo from mono signal
- Phase relationships between X/Y create spatial movement

### Harmonic Generation

- **Soft Clipping**: Adds odd harmonics (3rd, 5th, 7th...)
- **Wavefolding**: Creates both odd and even harmonics with complex phase relationships
- **Shape Complexity**: Non-linear equations naturally generate rich spectra

## Performance Characteristics

- **Audio Rate**: 96kHz (10.4μs per sample)
- **Visual Rate**: 1kHz with 10× slowdown factor
- **SPI Rate**: 8kHz coordinate transmission
- **Latency**: ~1ms parameter smoothing
- **Frequency Range**: 9+ octaves (130Hz to 133kHz)
- **Dynamic Range**: 20dB (0.1× to 10× gain)

This system essentially creates a **geometric oscillator** where mathematical curves become complex waveforms, with shape parameters controlling timbre, harmonic content, and spatial characteristics.
