// ============================================================================
// CIRCLE PROJECT - SYSTEM CONFIGURATION
// Comments state the practical range and what happens when moving the value.
// ============================================================================

#pragma once
#include <cstdint>

// ============================================================================
// DSP CORE
// ============================================================================

// Audio parameter smoothing (0.0001–0.01). Lower → slower, smoother moves; higher → quicker response, more zipper risk.
#ifndef PARAM_SMOOTH_COEFF
#define PARAM_SMOOTH_COEFF 0.001f
#endif

// Master normaliser enabled at boot (1 = keep audio/visual near target, 0 = raw engine levels).
#ifndef DSP_NORMALIZER_ENABLE_DEFAULT
#define DSP_NORMALIZER_ENABLE_DEFAULT 0
#endif

// Normaliser fast window in milliseconds. Lower → catches peaks instantly, can shimmer; higher → slower but calmer.
#ifndef DSP_NORMALIZER_FAST_MS
#define DSP_NORMALIZER_FAST_MS 0.1f
#endif

// Normaliser slow window in milliseconds. Lower → gain follows target quickly; higher → smoother long-term glide.
#ifndef DSP_NORMALIZER_SLOW_MS
#define DSP_NORMALIZER_SLOW_MS 30.0f
#endif

// Minimum gain clamp. Raise to keep minimum loudness, lower to allow deeper drops.
#ifndef DSP_NORMALIZER_MIN_GAIN
#define DSP_NORMALIZER_MIN_GAIN 0.4f
#endif

// Maximum gain boost. Raise to let quiet shapes come up, lower to keep makeup gain subtle.
#ifndef DSP_NORMALIZER_MAX_GAIN
#define DSP_NORMALIZER_MAX_GAIN 4.0f
#endif

// Normaliser RMS target (0–1). Lower → more headroom, quieter average; higher → hotter output.
#ifndef DSP_NORMALIZER_TARGET
#define DSP_NORMALIZER_TARGET 0.95f
#endif

// Ratio when above target. Larger value clamps harder; smaller value lets peaks through.
#ifndef DSP_NORMALIZER_RATIO_ABOVE
#define DSP_NORMALIZER_RATIO_ABOVE 5.0f
#endif

// Ratio when below target. Larger value boosts faster; zero disables upward action.
#ifndef DSP_NORMALIZER_RATIO_BELOW
#define DSP_NORMALIZER_RATIO_BELOW 2.0f
#endif

// Analytic normalization switch (1 = enable, 0 = disable)
#ifndef ANALYTIC_NORMALIZATION_ENABLE
#define ANALYTIC_NORMALIZATION_ENABLE 1
#endif

// Trochoid auto-normalisation (1 = pre-scale curve to ≈±1, 0 = raw math which can be very hot).
#ifndef TROCHOIDE_AUTONORM_ENABLE
#define TROCHOIDE_AUTONORM_ENABLE 1
#endif

// Optional clamp inside Superformula (1 = keep radius in safe band, 0 = unleash full range).
#ifndef ENABLE_SUPERFORMULA_CLAMP
#define ENABLE_SUPERFORMULA_CLAMP 0
#endif

// ============================================================================
// VISUAL / SPI
// ============================================================================

// Visual slowdown factor (1–1000). Lower → visuals track audio speed; higher → slower, clearer plotter trace.
#ifndef VISUAL_SLOWDOWN_FACTOR
#define VISUAL_SLOWDOWN_FACTOR 5
#endif

// Iterative attractor visual slowdown (higher → calmer Lorenz/de Jong visuals).
#ifndef ITERATIVE_VISUAL_SLOWDOWN_FACTOR
#define ITERATIVE_VISUAL_SLOWDOWN_FACTOR 10
#endif

// Safety limits for RK4 time step
// Controls maximum evolution speed
#ifndef ITERATIVE_MAX_DT
#define ITERATIVE_MAX_DT 0.1f
#endif

#ifndef ITERATIVE_MIN_DT  
#define ITERATIVE_MIN_DT 0.0001f
#endif

// Maximum coordinate value (prevent explosion)
// Lorenz can reach 50+, De Jong stays within ±4
#ifndef ITERATIVE_MAX_COORD
#define ITERATIVE_MAX_COORD 500.0f
#endif

// SPI send interval in microseconds. Lower → faster updates, higher CPU; higher → lighter load, less temporal detail.
#ifndef SPI_SEND_INTERVAL_US
#define SPI_SEND_INTERVAL_US 100
#endif

// Default SPI source (0 = visual path, 1 = monitor DAC output).
#ifndef SPI_MONITOR_DAC_OUTPUT
#define SPI_MONITOR_DAC_OUTPUT 0
#endif

// ============================================================================
// AUDIO RANGE & OUTPUT
// ============================================================================

// Lowest octave for FROT (C-1..C13). Lowering extends into sub-audio LFO rates.
#ifndef FROT_MIN_OCTAVE
#define FROT_MIN_OCTAVE 2
#endif

// Highest octave for FROT (C-1..C13). Raising adds top end but taxes bandwidth/headroom.
#ifndef FROT_MAX_OCTAVE 
#define FROT_MAX_OCTAVE 10
#endif

// Output gain knob range (mapped to P8). Lower MIN → quieter floor; higher MAX → more post-normaliser drive.
#ifndef MIN_OUTPUT_GAIN
#define MIN_OUTPUT_GAIN 0.2f
#endif

#ifndef MAX_OUTPUT_GAIN
#define MAX_OUTPUT_GAIN 5.0f
#endif

// ============================================================================
// SHAPING / EFFECTS
// ============================================================================

// Wavefolder quality (0 simple, 1 smooth, 2 sinusoidal). Lower → brighter/edgier; higher → warmer/softer.
#ifndef WAVEFOLDER_QUALITY
#define WAVEFOLDER_QUALITY 2
#endif

// Wavefolder drive (1.0–5.0). Lower → gentle saturation; higher → dense harmonic spray.
#ifndef WAVEFOLDER_DRIVE
#define WAVEFOLDER_DRIVE 5.0f
#endif

// Wavefolder threshold (0.3–1.0). Lower → folds sooner, more distortion; higher → more headroom.
#ifndef WAVEFOLDER_THRESHOLD
#define WAVEFOLDER_THRESHOLD 3.0f
#endif

// Simple wavefolder fold count (1–5). Lower → cleaner; higher → complex/glitchy.
#ifndef WAVEFOLDER_NUM_FOLDS
#define WAVEFOLDER_NUM_FOLDS 3
#endif

// Smooth wavefolder knee width (0.01–0.1). Lower → sharper knee; higher → rounder knee.
#ifndef WAVEFOLDER_SMOOTHNESS
#define WAVEFOLDER_SMOOTHNESS 0.01f
#endif

// Sinusoidal wavefolder scaling (0.5–1.0). Lower → quieter, softer; higher → louder, richer.
#ifndef WAVEFOLDER_SINE_SCALE
#define WAVEFOLDER_SINE_SCALE 0.5f
#endif

// Mono radius Haas width (0–1). Lower → mono centre; higher → wider stereo via short delay.
#ifndef MONO_RADIUS_STEREO_WIDTH
#define MONO_RADIUS_STEREO_WIDTH 0.7f
#endif

// ============================================================================
// HARDWARE & IO
// ============================================================================

#define SPI_CLOCK_SPEED 20000000
#define CS_PIN PIN_SPI_SS

#define ENCODER_1_PIN_A 24
#define ENCODER_1_PIN_B 25
#define ENCODER_2_PIN_A 26
#define ENCODER_2_PIN_B 27

#define MODE_SWITCH_BUTTON 28
#define RESEED_BUTTON 29

#ifdef ADC_RESOLUTION
#undef ADC_RESOLUTION
#endif
#define ADC_RESOLUTION 4096.0f
#define ADC_CHANNELS 8

// Analog EMA alpha (0.01–0.2). Lower → steadier readings; higher → faster tracking, more noise.
#define INPUT_EMA_ALPHA 0.015f

// Analog deadband (0–0.1). Higher → ignores more jitter; lower → reacts to tiny movements.
#ifndef INPUT_DEADBAND
#define INPUT_DEADBAND 0.0001f
#endif

// ============================================================================
// DISPLAY MAPPING
// ============================================================================

#define SCREEN_MIN 0
#define SCREEN_MAX 720
#define SCREEN_CENTER_X 359
#define SCREEN_CENTER_Y 359

// ============================================================================
// TIMING / BUFFERS
// ============================================================================

// DC blocker cutoff in Hz. Lower → keeps sub bass; higher → clears low-end rumble faster.
#define DC_BLOCK_FREQ_HZ 10.0f

#define HAAS_MAX_DELAY_MS 20
#define HAAS_BUFFER_SIZE 1920

#define BUTTON_DEBOUNCE_MS 200
#define SEND_INTERVAL_MS 1

// ============================================================================
// ENGINE & PROTOCOL
// ============================================================================

#define NUM_ENGINES 8  //
#define NUM_OUTPUT_MODES 6

#define PLOTTER_PROTOCOL_VERSION 4

// ============================================================================
// DERIVED VALUES (DO NOT EDIT)
// ============================================================================

#define BASE_FREQ_C1 32.70f
#define HAAS_DELAY_SAMPLES_CALC ((int)(MONO_RADIUS_STEREO_WIDTH * HAAS_BUFFER_SIZE))

// ============================================================================
