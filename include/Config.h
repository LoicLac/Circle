// ==============================================================================
// CIRCLE PROJECT - SYSTEM CONFIGURATION
// ==============================================================================
// Single source of truth for all system parameters
// Edit this file to configure performance, visual, audio, and processing settings
// ==============================================================================

#pragma once
#include <cstdint>

// ==============================================================================
// 1. PERFORMANCE SETTINGS
// ==============================================================================

// Oversampling (2x audio processing for anti-aliasing)
// 0 = Disabled (saves ~40% CPU)
// 1 = Enabled (2x oversampling, better audio quality)
#ifndef ENABLE_OVERSAMPLING
#define ENABLE_OVERSAMPLING 1
#endif

// Parameter smoothing coefficient (audio rate)
// Lower = smoother but slower response
// Higher = faster response but potential zipper noise
// Range: 0.0001 to 0.01
#ifndef PARAM_SMOOTH_COEFF
#define PARAM_SMOOTH_COEFF 0.001f  // ~1ms smoothing at 96kHz
#endif

// Superformula safety clamping
// 0 = Pure math (may produce extreme values)
// 1 = Safety clamp (0.01-5.0 range, prevents instability)
#ifndef ENABLE_SUPERFORMULA_CLAMP
#define ENABLE_SUPERFORMULA_CLAMP 0
#endif

// ==============================================================================
// 2. VISUAL / SPI OUTPUT SETTINGS
// ==============================================================================

// Visual slowdown factor (how much slower visual is than audio)
// Higher = slower, clearer shape visualization
// Lower = faster, more audio-like movement
// Range: 1 to 1000
#ifndef VISUAL_SLOWDOWN_FACTOR
#define VISUAL_SLOWDOWN_FACTOR 10  // Visual runs 10x slower than audio
#endif

// SPI packet transmission rate (microseconds)
// 1000µs = 1kHz, 500µs = 2kHz, 250µs = 4kHz, 125µs = 8kHz
// Lower = faster updates, more CPU usage
// Higher = slower updates, less CPU usage
#ifndef SPI_SEND_INTERVAL_US
#define SPI_SEND_INTERVAL_US 125  // 8 kHz default
#endif

// SPI output source mode (default at startup)
// 0 = Visual mode (ProcessVisual, slow clear shapes)
// 1 = DAC Monitor mode (samples actual DAC output)
#ifndef SPI_MONITOR_DAC_OUTPUT
#define SPI_MONITOR_DAC_OUTPUT 0  // Default: monitor DAC
#endif

// ==============================================================================
// 3. AUDIO / FREQUENCY RANGE SETTINGS
// ==============================================================================

// frot frequency range (octave notation)
// MIN_OCTAVE: Starting octave (C1=1, C0=0, C-1=-1)
// MAX_OCTAVE: Ending octave (C9=9, C11=11, C13=13)
// Total range = MAX - MIN octaves
//
// Octave reference:
// C-1 = 8.18 Hz   (LFO rate)
// C0  = 16.35 Hz  (Sub-bass)
// C1  = 32.70 Hz  (Bass)
// C3  = 130.81 Hz (Low-mid)
// C5  = 523.25 Hz (High)
// C7  = 2093 Hz   (Treble)
// C9  = 8372 Hz   (Near ultrasonic)
// C11 = 33488 Hz  (Ultrasonic)
// C13 = 133952 Hz (Extreme ultrasonic)
#ifndef FROT_MIN_OCTAVE
#define FROT_MIN_OCTAVE 1  // C3 = 130.81 Hz
#endif

#ifndef FROT_MAX_OCTAVE
#define FROT_MAX_OCTAVE 15  // C13 = 133,952 Hz (10 octaves total)
#endif

// Output gain range (P8 control)
// Controls master volume scaling
#ifndef MIN_OUTPUT_GAIN
#define MIN_OUTPUT_GAIN 0.4f  // 10% minimum
#endif

#ifndef MAX_OUTPUT_GAIN
#define MAX_OUTPUT_GAIN 10.0f  // 500% maximum
#endif

// ==============================================================================
// 4. AUDIO PROCESSING / EFFECTS SETTINGS
// ==============================================================================

// Wavefolder quality (saturation mode 2)
// 0 = Simple/Fast (hard folds, CPU-efficient, aggressive)
// 1 = Smooth (softened transitions, balanced, musical)
// 2 = Sinusoidal (analog-style, warmest, complex harmonics)
#ifndef WAVEFOLDER_QUALITY
#define WAVEFOLDER_QUALITY 2  // Default: analog-style
#endif

// --- Wavefolder Parameters (Fine-tuning) ---

// Wavefolder input drive/gain (how hard signal is driven into folding)
// Higher = more aggressive folding, more harmonics
// Range: 1.0 to 5.0 (typical: 1.3 to 2.0)
#ifndef WAVEFOLDER_DRIVE
#define WAVEFOLDER_DRIVE 2.0f  // Simple: 1.5, Smooth: 1.3, Sine: 2.0
#endif

// Wavefolder threshold (where folding begins)
// Lower = earlier/more folding, Higher = later/less folding
// Range: 0.3 to 1.0
#ifndef WAVEFOLDER_THRESHOLD
#define WAVEFOLDER_THRESHOLD 0.95f  // Simple/Smooth: 0.65-0.7, not used for Sine
#endif

// Number of folds (Simple wavefolder only)
// More folds = more complex harmonic content
// Range: 1 to 5
#ifndef WAVEFOLDER_NUM_FOLDS
#define WAVEFOLDER_NUM_FOLDS 6  // Default: 3 folds
#endif

// Wavefolder smoothness (Smooth wavefolder only)
// Controls transition region width around fold points
// Higher = smoother transitions, Lower = sharper folds
// Range: 0.01 to 0.1
#ifndef WAVEFOLDER_SMOOTHNESS
#define WAVEFOLDER_SMOOTHNESS 0.01f  // Default: 0.05 (soft knee)
#endif

// Sinusoidal wavefolder scaling
// Controls output amplitude of sine-based folder
// Range: 0.5 to 1.0
#ifndef WAVEFOLDER_SINE_SCALE
#define WAVEFOLDER_SINE_SCALE 1.0f  // Default: 0.85
#endif

// Mono Radius Haas stereo width
// Adds psychoacoustic stereo width to mono radius mode
// 0.0 = Pure mono (no stereo width)
// 0.5 = Medium width (~10ms delay, balanced)
// 1.0 = Maximum width (~20ms delay, very wide)
// Range: 0.0 to 1.0
#ifndef MONO_RADIUS_STEREO_WIDTH
#define MONO_RADIUS_STEREO_WIDTH 0.8f  // Subtle width
#endif

// ==============================================================================
// 5. HARDWARE / PIN CONFIGURATION
// ==============================================================================

// SPI pins (Daisy Seed standard)
#define SPI_CLOCK_SPEED 20000000  // 20 MHz
#define CS_PIN PIN_SPI_SS         // D7 (Chip Select)

// Encoder pins
#define ENCODER_1_PIN_A 24  // D24 - Engine selector
#define ENCODER_1_PIN_B 25  // D25
#define ENCODER_2_PIN_A 26  // D26 - Sonifier/Saturation selector
#define ENCODER_2_PIN_B 27  // D27

// Mode switch button
#define MODE_SWITCH_BUTTON 28  // D28 - SPI source toggle

// Analog input configuration
// ADC Resolution: 12-bit = 4096 discrete levels (0 to 4095)
// Using 4096.0f ensures full range: ADC=4095 → normalized=0.9998 ≈ 1.0
#define ADC_RESOLUTION 4096.0f  // 12-bit ADC divisor (4096 levels)
#define ADC_CHANNELS 8          // A0-A7

// EMA filter alpha (analog input smoothing)
// Lower = smoother but slower response
// Higher = faster response but more jitter
// Range: 0.01 to 0.2
#define INPUT_EMA_ALPHA 0.01f  // ~40Hz cutoff

// ==============================================================================
// 6. SCREEN / COORDINATE MAPPING
// ==============================================================================

// Screen dimensions and margins
#define SCREEN_MIN 4               // 4px margin
#define SCREEN_MAX 715             // 720x720 display (4-715 range)
#define SCREEN_CENTER_X 360        // Center X
#define SCREEN_CENTER_Y 360        // Center Y

// ==============================================================================
// 7. TIMING / BUFFER CONFIGURATION
// ==============================================================================

// DC blocking filter frequency (highpass)
#define DC_BLOCK_FREQ_HZ 20.0f  // 5 Hz (removes DC drift)

// Haas effect configuration (Mono Radius stereo width)
#define HAAS_MAX_DELAY_MS 20  // Maximum delay: 20ms
#define HAAS_BUFFER_SIZE 1920  // 20ms at 96 kHz

// Button debounce time
#define BUTTON_DEBOUNCE_MS 200  // 200ms

// SPI send interval for loop timing
#define SEND_INTERVAL_MS 1  // 1ms (not used if SPI_SEND_INTERVAL_US is defined)

// ==============================================================================
// 8. ENGINE CONFIGURATION
// ==============================================================================

// Number of engines available
#define NUM_ENGINES 5

// Number of output modes (sonifier × saturation combinations)
#define NUM_OUTPUT_MODES 6  // 2 sonifiers × 3 saturations

// ==============================================================================
// 9. PROTOCOL / COMMUNICATION
// ==============================================================================

// SPI protocol version
#define PLOTTER_PROTOCOL_VERSION 4

// ==============================================================================
// 10. PRESETS & QUICK CONFIGS
// ==============================================================================

// Uncomment ONE preset below to quickly configure the system
// Or leave all commented to use the individual settings above

// --- BASS/SUB-BASS PRESET ---
// #define PRESET_BASS
#ifdef PRESET_BASS
    #undef FROT_MIN_OCTAVE
    #undef FROT_MAX_OCTAVE
    #undef VISUAL_SLOWDOWN_FACTOR
    #define FROT_MIN_OCTAVE 0      // C0 = 16.35 Hz
    #define FROT_MAX_OCTAVE 5      // C5 = 523.25 Hz
    #define VISUAL_SLOWDOWN_FACTOR 20  // Slower for deep bass visualization
#endif

// --- MUSICAL/MELODIC PRESET ---
// #define PRESET_MUSICAL
#ifdef PRESET_MUSICAL
    #undef FROT_MIN_OCTAVE
    #undef FROT_MAX_OCTAVE
    #undef WAVEFOLDER_QUALITY
    #define FROT_MIN_OCTAVE 2      // C2 = 65.41 Hz
    #define FROT_MAX_OCTAVE 8      // C8 = 4186 Hz
    #define WAVEFOLDER_QUALITY 1   // Smooth, musical
#endif

// --- HIGH FREQUENCY/ULTRASONIC PRESET ---
// #define PRESET_ULTRASONIC
#ifdef PRESET_ULTRASONIC
    #undef FROT_MIN_OCTAVE
    #undef FROT_MAX_OCTAVE
    #undef VISUAL_SLOWDOWN_FACTOR
    #define FROT_MIN_OCTAVE 5      // C5 = 523.25 Hz
    #define FROT_MAX_OCTAVE 11     // C11 = 33,488 Hz
    #define VISUAL_SLOWDOWN_FACTOR 5  // Faster for high freq
#endif

// --- PERFORMANCE/LOW CPU PRESET ---
// #define PRESET_PERFORMANCE
#ifdef PRESET_PERFORMANCE
    #undef ENABLE_OVERSAMPLING
    #undef SPI_SEND_INTERVAL_US
    #undef WAVEFOLDER_QUALITY
    #define ENABLE_OVERSAMPLING 0      // Disable oversampling
    #define SPI_SEND_INTERVAL_US 1000  // 1 kHz (slower SPI)
    #define WAVEFOLDER_QUALITY 0       // Fast wavefolder
#endif

// --- HIGH QUALITY/MAX QUALITY PRESET ---
// #define PRESET_HIGH_QUALITY
#ifdef PRESET_HIGH_QUALITY
    #undef ENABLE_OVERSAMPLING
    #undef WAVEFOLDER_QUALITY
    #undef PARAM_SMOOTH_COEFF
    #define ENABLE_OVERSAMPLING 1      // Enable oversampling
    #define WAVEFOLDER_QUALITY 2       // Analog-style wavefolder
    #define PARAM_SMOOTH_COEFF 0.0005f // Extra smooth
#endif

// ==============================================================================
// 11. CALCULATED VALUES (DO NOT EDIT)
// ==============================================================================

// These are computed from the settings above

// Base frequency for C1 (MIDI note 24)
#define BASE_FREQ_C1 32.70f  // Hz

// Haas delay samples calculation
#define HAAS_DELAY_SAMPLES_CALC ((int)(MONO_RADIUS_STEREO_WIDTH * HAAS_BUFFER_SIZE))

// ==============================================================================
// END OF CONFIGURATION
// ==============================================================================

