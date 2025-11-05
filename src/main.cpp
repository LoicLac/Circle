#include "DaisyDuino.h"
#include <SPI.h>
#include <cmath>

// System configuration (centralized)
#include "Config.h"
#include "shared_protocol.h"

// Engine includes
#include "DSPEngine.h"
#include "ParameterMap.h"
#include "HarmonicXYEngine.h"
#include "EFSEngine.h"
#include "LorenzAttractorEngine.h"
#include "DeJongAttractorEngine.h"
#include "SuperformulaCascadeEngine.h"
#include "RosePolarEngine.h"
#include "TrochoideEngine.h"
#include "SuperformulaEngine.h"

// Controller includes
#include "EncoderController.h"
#include "InputController.h"
#include "OnePoleFilter.h"

// ============================================================================
// CONFIGURATION (from Config.h)
// ============================================================================

// Timing
const unsigned long SEND_INTERVAL_US = SPI_SEND_INTERVAL_US;

// ============================================================================
// ENGINE INSTANCES
// ============================================================================

HarmonicXYEngine harmonic_engine;
EFSEngine efs_engine;
LorenzAttractorEngine lorenz_engine;
DeJongAttractorEngine dejong_engine;
SuperformulaCascadeEngine superformula_cascade_engine;
RosePolarEngine rose_engine;
TrochoideEngine trochoid_engine;
SuperformulaEngine superformula_engine;

// Array of engine pointers (NUM_ENGINES defined in Config.h)
DSPEngine* engines[NUM_ENGINES] = {
    &harmonic_engine,               // 0: Harmonic XY
    &efs_engine,                    // 1: Elliptic Fourier Series
    &lorenz_engine,                 // 2: Lorenz Attractor
    &dejong_engine,                 // 3: De Jong Attractor (NEW)
    &superformula_cascade_engine,   // 4: Superformula Cascade
    &rose_engine,                   // 5: Rose Polar
    &trochoid_engine,               // 6: Trochoid
    &superformula_engine            // 7: Superformula (classic)
};

DSPEngine* current_engine = &harmonic_engine;
uint8_t current_engine_index = 0;

// ============================================================================
// CONTROLLERS AND FILTERS
// ============================================================================

EncoderController encoder_engine;      // Engine selector (D24/D25)
EncoderController encoder_sonifier;    // Sonifier selector (D26/D27)
InputController input_controller;

// DC blocking filters (5 Hz highpass)
OnePoleFilter dc_block_left;
OnePoleFilter dc_block_right;

// Sonifier mode
enum SonifierMode {
    SONIFIER_XY_DIRECT = 0,
    SONIFIER_MONO_RADIUS = 1
};

// Global output gain (controlled by P8, defined in Config.h)
volatile float output_gain = 1.0f;  // Mid-range default (will be overridden by P8)

// Saturation modes
enum SaturationMode {
    SATURATION_NONE = 0,
    SATURATION_SOFT = 1,
    SATURATION_WAVEFOLD = 2  // Changed from TUBE to WAVEFOLD
};

// Wavefolder quality selection (configurable via platformio.ini)
#ifndef WAVEFOLDER_QUALITY
#define WAVEFOLDER_QUALITY 2  // Default: 2=Smooth (best balance)
#endif
// 0 = Simple/Fast (hard folds, CPU-efficient)
// 1 = Smooth (softened transitions, musical)
// 2 = Sinusoidal (analog-style, warmest)

// Combined mode tracking (6 states: 2 sonifiers × 3 saturations)
struct OutputMode {
    SonifierMode sonifier;
    SaturationMode saturation;
};
// Initialize to match encoder position 0 (XY_DIRECT + NONE)
OutputMode current_output_mode = {SONIFIER_XY_DIRECT, SATURATION_NONE};

// ============================================================================
// DAC OUTPUT MONITORING (for SPI)
// ============================================================================

// SPI source mode (runtime switchable via button on D28)
enum SPISourceMode {
    SPI_SOURCE_VISUAL = 0,      // ProcessVisual() - slow, clear shapes
    SPI_SOURCE_DAC_MONITOR = 1  // Monitor actual DAC output - fast, audio-rate
};

// Default mode (from Config.h)
volatile SPISourceMode spi_source_mode = (SPISourceMode)SPI_MONITOR_DAC_OUTPUT;

// Shared buffer to store latest DAC output coordinates
// Updated at 96 kHz in AudioCallback, read at configured rate in loop()
volatile float dac_output_x = 0.0f;
volatile float dac_output_y = 0.0f;

// Button debouncing (from Config.h)
unsigned long last_button_press = 0;

// ============================================================================
// HAAS EFFECT FOR MONO RADIUS (Stereo Width from Config.h)
// ============================================================================

// Haas delay parameters (from Config.h)
const float HAAS_STEREO_WIDTH = MONO_RADIUS_STEREO_WIDTH;
const int HAAS_DELAY_SAMPLES = HAAS_DELAY_SAMPLES_CALC;

// Circular buffer for Haas effect (only used in Mono Radius mode)
float haas_buffer[HAAS_BUFFER_SIZE];
int haas_buffer_pos = 0;

// Soft clipper (tanh-based, adds odd harmonics)
inline float CircleSoftClip(float x) {
    return tanhf(x * 1.2f);
}

// ============================================================================
// WAVEFOLDER VARIANTS (3 quality levels)
// ============================================================================

// VARIANT 1: Simple/Fast Wavefolder (hard reflections, efficient)
// Best for: CPU efficiency, aggressive digital sound
inline float CircleWavefolder_Simple(float x) {
    x *= WAVEFOLDER_DRIVE;  // Drive into folding (from Config.h)
    
    // Hard folds (number from Config.h)
    for (int i = 0; i < WAVEFOLDER_NUM_FOLDS; i++) {
        if (x > WAVEFOLDER_THRESHOLD) {
            x = 2.0f * WAVEFOLDER_THRESHOLD - x;
        } else if (x < -WAVEFOLDER_THRESHOLD) {
            x = -2.0f * WAVEFOLDER_THRESHOLD - x;
        }
    }
    
    // Safety clip
    if (x > 1.0f) x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    return x;
}

// VARIANT 2: Smooth Wavefolder (softened transitions, musical)
// Best for: Balance of character and smoothness
inline float CircleWavefolder_Smooth(float x) {
    x *= WAVEFOLDER_DRIVE;  // Drive (from Config.h)
    
    // 2 smooth folds with interpolated transitions
    for (int i = 0; i < 2; i++) {
        if (x > WAVEFOLDER_THRESHOLD + WAVEFOLDER_SMOOTHNESS) {
            x = 2.0f * WAVEFOLDER_THRESHOLD - x;
        } else if (x > WAVEFOLDER_THRESHOLD - WAVEFOLDER_SMOOTHNESS) {
            // Smooth transition using polynomial
            float t = (x - (WAVEFOLDER_THRESHOLD - WAVEFOLDER_SMOOTHNESS)) / (2.0f * WAVEFOLDER_SMOOTHNESS);
            float folded = 2.0f * WAVEFOLDER_THRESHOLD - x;
            x = x + t * (folded - x);
        }
        
        if (x < -WAVEFOLDER_THRESHOLD - WAVEFOLDER_SMOOTHNESS) {
            x = -2.0f * WAVEFOLDER_THRESHOLD - x;
        } else if (x < -WAVEFOLDER_THRESHOLD + WAVEFOLDER_SMOOTHNESS) {
            float t = (-x - (WAVEFOLDER_THRESHOLD - WAVEFOLDER_SMOOTHNESS)) / (2.0f * WAVEFOLDER_SMOOTHNESS);
            float folded = -2.0f * WAVEFOLDER_THRESHOLD - x;
            x = x + t * (folded - x);
        }
    }
    
    if (x > 1.0f) x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    return x;
}

// VARIANT 3: Sinusoidal Wavefolder (analog-style, warmest)
// Best for: Analog-like character, complex harmonics, smoothest
inline float CircleWavefolder_Sine(float x) {
    // Based on Serge/Buchla-style sine waveshaping
    // Creates smooth, musical folds with rich harmonics
    x *= WAVEFOLDER_DRIVE;  // Drive (from Config.h)
    
    // Sinusoidal folding function
    // Maps input through sin(x) which naturally folds at π intervals
    if (x > M_PI) {
        x = M_PI - fmodf(x - M_PI, 2.0f * M_PI);
        if (x < -M_PI) x += 2.0f * M_PI;
    } else if (x < -M_PI) {
        x = -M_PI + fmodf(-x - M_PI, 2.0f * M_PI);
        if (x > M_PI) x -= 2.0f * M_PI;
    }
    
    float output = sinf(x * 1.5f) * WAVEFOLDER_SINE_SCALE;  // Scale (from Config.h)
    
    if (output > 1.0f) output = 1.0f;
    if (output < -1.0f) output = -1.0f;
    return output;
}

// Apply saturation based on mode
inline float ApplySaturation(float x, SaturationMode mode) {
    switch(mode) {
        case SATURATION_SOFT:
            return CircleSoftClip(x);
        case SATURATION_WAVEFOLD:
            // Select wavefolder variant based on quality setting
            #if WAVEFOLDER_QUALITY == 0
                return CircleWavefolder_Simple(x);   // Fast, hard folds
            #elif WAVEFOLDER_QUALITY == 1
                return CircleWavefolder_Smooth(x);   // Balanced, musical
            #else
                return CircleWavefolder_Sine(x);     // Analog-style, warmest
            #endif
        default:  // SATURATION_NONE
            if (x > 1.0f) return 1.0f;
            if (x < -1.0f) return -1.0f;
            return x;
    }
}

// ============================================================================
// AUDIO CALLBACK (96 kHz, independent from SPI)
// ============================================================================

void AudioCallback(float **in, float **out, size_t size) {
    for (size_t i = 0; i < size; i++) {
        PhysicsPoint point = current_engine->ProcessAudio();
        
        float left, right;
        
        // Select sonification mode (use current_output_mode.sonifier)
        switch(current_output_mode.sonifier) {
            case SONIFIER_XY_DIRECT:
                left = point.x;
                right = point.y;
                break;
                
            case SONIFIER_MONO_RADIUS: {
                float radius = sqrtf(point.x * point.x + point.y * point.y);
                
                // Apply Haas effect for stereo width
                if (HAAS_STEREO_WIDTH > 0.01f) {
                    // Left channel: direct (no delay)
                    left = radius;
                    
                    // Right channel: delayed by Haas amount
                    int read_pos = (haas_buffer_pos - HAAS_DELAY_SAMPLES + HAAS_BUFFER_SIZE) % HAAS_BUFFER_SIZE;
                    right = haas_buffer[read_pos];
                    
                    // Store current radius in buffer for next iteration
                    haas_buffer[haas_buffer_pos] = radius;
                    haas_buffer_pos = (haas_buffer_pos + 1) % HAAS_BUFFER_SIZE;
                } else {
                    // Pure mono (no stereo width)
                    left = right = radius;
                }
                break;
            }
        }
        
        // Apply DC blocking
        left = dc_block_left.Process(left);
        right = dc_block_right.Process(right);
        
        // Apply dynamic gain (P8)
        left *= output_gain;
        right *= output_gain;
        
        // Apply saturation
        out[0][i] = ApplySaturation(left, current_output_mode.saturation);
        out[1][i] = ApplySaturation(right, current_output_mode.saturation);
        
        // Always store ACTUAL DAC output for SPI monitoring (if mode is switched to DAC Monitor)
        // Captures AFTER all processing: sonification, DC block, gain, wavefolder
        dac_output_x = out[0][i];  // Left channel (fully processed)
        dac_output_y = out[1][i];  // Right channel (fully processed)
    }
}

// ============================================================================
// SETUP
// ============================================================================

void setup() {
    // Initialize Daisy hardware with audio enabled at 96 kHz
    DAISY.init(DAISY_SEED, AUDIO_SR_96K);
    
    // CRITICAL: Force 12-bit ADC resolution (Daisy Seed defaults may vary)
    // Without this, analogRead() might return 10-bit (0-1023) values!
    analogReadResolution(12);  // Ensure full 12-bit range (0-4095)
    
    // Initialize all engines with 96 kHz for audio processing
    for (int i = 0; i < NUM_ENGINES; i++) {
        engines[i]->Init(96000.0f);  // 96 kHz for audio callback
    }
    
    // Initialize encoders with correct wrap limits
    encoder_engine.Init(ENCODER_1_PIN_A, ENCODER_1_PIN_B, NUM_ENGINES);     // Engine selector
    encoder_sonifier.Init(ENCODER_2_PIN_A, ENCODER_2_PIN_B, 6);   // 6 output modes (0-5)
    
    // Initialize input controller
    input_controller.Init();
    
    // Initialize DC blocking filters (from Config.h)
    dc_block_left.Init(96000.0f, DC_BLOCK_FREQ_HZ, true);   // true = highpass
    dc_block_right.Init(96000.0f, DC_BLOCK_FREQ_HZ, true);
    
    // Initialize Haas buffer to silence
    for (int i = 0; i < HAAS_BUFFER_SIZE; i++) {
        haas_buffer[i] = 0.0f;
    }
    
    // Initialize output mode to match encoder position 0 (XY_DIRECT + NONE)
    current_output_mode.sonifier = SONIFIER_XY_DIRECT;
    current_output_mode.saturation = SATURATION_NONE;
    
    // Configure mode switch button (D28)
    pinMode(MODE_SWITCH_BUTTON, INPUT_PULLUP);  // Active LOW (press = GND)
    pinMode(RESEED_BUTTON, INPUT_PULLUP);       // Active LOW (press = GND)
    
    // Configure SPI
    pinMode(CS_PIN, OUTPUT);
    digitalWrite(CS_PIN, HIGH);  // Idle state (CS inactive)
    SPI.begin();
    
    // Set initial engine
    current_engine = engines[0];
    current_engine_index = 0;
    
    // Start audio processing (96 kHz audio callback)
    DAISY.begin(AudioCallback);
    
    // Optional: Initialize USB Serial for debugging
    // Serial.begin(115200);
    // Serial.println("7 Engine XY Audio@96kHz+SPI - Ready");
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
    static unsigned long last_send_time = 0;
    
    // Check mode switch button (D28) - toggle between Visual and DAC Monitor
    if (digitalRead(MODE_SWITCH_BUTTON) == LOW) {  // Button pressed (active LOW)
        unsigned long now = millis();
        if (now - last_button_press > BUTTON_DEBOUNCE_MS) {
            // Toggle SPI source mode
            spi_source_mode = (spi_source_mode == SPI_SOURCE_VISUAL) 
                              ? SPI_SOURCE_DAC_MONITOR 
                              : SPI_SOURCE_VISUAL;
            last_button_press = now;
            
            // Optional: Add visual/audio feedback here
            // Serial.println(spi_source_mode == SPI_SOURCE_VISUAL ? "Mode: VISUAL" : "Mode: DAC MONITOR");
        }
    }

    // Randomize state button (D29) - reseed iterative attractors
    static bool reseed_button_last = false;
    bool reseed_pressed = (digitalRead(RESEED_BUTTON) == LOW);
    if (reseed_pressed && !reseed_button_last) {
        current_engine->RandomizeState(micros());
    }
    reseed_button_last = reseed_pressed;
    
    // Process encoders
    encoder_engine.Process();
    encoder_sonifier.Process();
    
    // Check for engine change (Encoder 1)
    if (encoder_engine.HasChanged()) {
        current_engine_index = encoder_engine.GetCurrentEngine();
        current_engine = engines[current_engine_index];
    }
    
    // Check for output mode change (Encoder 2: 6 combinations)
    if (encoder_sonifier.HasChanged()) {
        uint8_t mode_index = encoder_sonifier.GetCurrentEngine();
        mode_index = mode_index % 6;  // Safety wrap to 6 states
        
        // Map to sonifier + saturation combination
        // 0,1,2 → XY_DIRECT with SAT_NONE/SOFT/TUBE
        // 3,4,5 → MONO_RADIUS with SAT_NONE/SOFT/TUBE
        current_output_mode.sonifier = (SonifierMode)(mode_index / 3);
        current_output_mode.saturation = (SaturationMode)(mode_index % 3);
        
        // Reset DC blocking on mode change
        dc_block_left.Reset();
        dc_block_right.Reset();
    }
    
    // Process input controls (read and smooth all analog inputs)
    input_controller.Process();
    
    // P8 (A7): Global output gain
    float gain_pot = input_controller.GetParameter(7);
    output_gain = MIN_OUTPUT_GAIN + (gain_pot * (MAX_OUTPUT_GAIN - MIN_OUTPUT_GAIN));
    
    // Update engine parameters
    // P1 (A0): Rotation frequency control (configurable range via platformio.ini)
    // Configurable via FROT_MIN_OCTAVE and FROT_MAX_OCTAVE
    
    float cv_input = input_controller.GetParameter(0);  // 0.0 to 1.0
    
    // Calculate frequency range from octave settings (from Config.h)
    const float MIN_FREQ = BASE_FREQ_C1 * powf(2.0f, (float)(FROT_MIN_OCTAVE - 1));
    const float OCTAVE_RANGE = (float)(FROT_MAX_OCTAVE - FROT_MIN_OCTAVE);
    
    // Map input (0-1) to octave range, then calculate frequency
    // Formula: freq = min_freq × 2^(input × octave_range)
    float frot_freq = MIN_FREQ * powf(2.0f, cv_input * OCTAVE_RANGE);
    
    // At cv_input = 0.0: frot_freq = MIN_FREQ (e.g., C1 = 32.70 Hz)
    // At cv_input = 1.0: frot_freq = MIN_FREQ × 2^OCTAVE_RANGE (e.g., C9 = 8,372 Hz)
    
    current_engine->SetFrequency(frot_freq);
    
    // P2-P7: Engine-specific parameters (P8 no longer sent to engines)
    // Note: Each engine's PARAMS[7] array still defines P8 (unused, harmless)
    for (int i = 1; i < 7; i++) {  // Changed from i < 8
        float param_value = input_controller.GetParameter(i);
        current_engine->SetParameterNormalized(i, param_value);
    }
    
    // Send XY coordinate packets at configured rate
    unsigned long current_time = micros();
    if (current_time - last_send_time >= SEND_INTERVAL_US) {
        last_send_time = current_time;
        
        PhysicsPoint point;
        
        // Runtime switchable SPI source mode
        if (spi_source_mode == SPI_SOURCE_DAC_MONITOR) {
            // MODE 1: Monitor actual DAC output (sampled at configured rate)
            // Read the latest coordinates from audio callback
            point.x = dac_output_x;
            point.y = dac_output_y;
        } else {
            // MODE 0: Generate coordinates from current engine for visual display
            // Visual runs slower than audio for clear shape visualization
            // Audio: 96 kHz at frot frequency (full speed sonification)
            // Visual: at frot/VISUAL_SLOWDOWN_FACTOR (slow rotation for plotter)
            point = current_engine->ProcessVisual();
        }
        
        // Map normalized coordinates [-1.0, 1.0] to screen coordinates
        float normalized_x = (point.x + 1.0f) / 2.0f;  // 0.0 to 1.0
        float normalized_y = (point.y + 1.0f) / 2.0f;  // 0.0 to 1.0
        
        // Clamp to prevent overflow
        if (normalized_x < 0.0f) normalized_x = 0.0f;
        if (normalized_x > 1.0f) normalized_x = 1.0f;
        if (normalized_y < 0.0f) normalized_y = 0.0f;
        if (normalized_y > 1.0f) normalized_y = 1.0f;
        
        // Map to screen coordinates
        uint16_t screen_x = SCREEN_MIN + (uint16_t)(normalized_x * (SCREEN_MAX - SCREEN_MIN));
        uint16_t screen_y = SCREEN_MIN + (uint16_t)(normalized_y * (SCREEN_MAX - SCREEN_MIN));
        
        // Build coordinate packet
        PlotterPacket packet;
        packet.x = screen_x;
        packet.y = screen_y;
        
        // Send coordinate packet via SPI
        SPISettings spi_settings(SPI_CLOCK_SPEED, MSBFIRST, SPI_MODE0);
        SPI.beginTransaction(spi_settings);
        digitalWrite(CS_PIN, LOW);   // Assert CS (select slave)
        SPI.transfer((uint8_t*)&packet, sizeof(packet));
        digitalWrite(CS_PIN, HIGH);  // Deassert CS (release slave)
        SPI.endTransaction();
    }
    
    // Small delay to prevent tight spinning (loop runs at ~1 kHz)
    delay(1);
}
