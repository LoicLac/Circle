#pragma once
#include <cstdint>
#include <cmath>
#include "ParameterMap.h"

// Default visual slowdown factor (can be overridden by build flag)
#ifndef VISUAL_SLOWDOWN_FACTOR
#define VISUAL_SLOWDOWN_FACTOR 10
#endif

// Parameter interpolation coefficient (for 96 kHz: 0.001 = ~1ms smoothing)
#ifndef PARAM_SMOOTH_COEFF
#define PARAM_SMOOTH_COEFF 0.001f
#endif

// Physics point structure (normalized coordinates -1.0 to 1.0)
struct PhysicsPoint {
    float x;
    float y;
};

// Base class for all DSP engines
class DSPEngine {
public:
    virtual ~DSPEngine() = default;
    
    // Initialize engine with sample rate
    virtual void Init(float sample_rate) = 0;
    
    // Get parameter definitions (engine-specific)
    virtual const ParameterDef* GetParameterDefs() const = 0;
    virtual uint8_t GetParameterCount() const = 0;
    
    // New method: accepts normalized input, maps via table, calls SetParameter
    void SetParameterNormalized(uint8_t index, float normalized_value) {
        // index is 1-7 for P2-P8, adjust to 0-6 for array
        uint8_t array_index = index - 1;
        if (array_index >= 7) return;  // Safety bounds check
        
        const ParameterDef* params = GetParameterDefs();
        float mapped = MapParameter(params[array_index], normalized_value);
        SetParameter(index, mapped);
    }
    
    // Main entry points
    PhysicsPoint Process() { return ProcessAudio(); }  // Alias for compatibility
    
    PhysicsPoint ProcessAudio() {
        // Smooth parameters for zipper-free audio (called at audio rate)
        SmoothParameters();
        
        PhysicsPoint p = CalculatePoint(audio_phase_);
        AdvancePhase(audio_phase_, audio_phase_increment_);
        return p;
    }
    
    PhysicsPoint ProcessVisual() {
        // Visual uses target parameters directly (no smoothing needed at 1 kHz)
        PhysicsPoint p = CalculatePoint(visual_phase_);
        AdvancePhase(visual_phase_, visual_phase_increment_);
        return p;
    }
    
    // Set rotation frequency (P1 - common to all engines)
    virtual void SetFrequency(float freq_hz) = 0;
    
    // Set engine-specific parameter (index 1-7 for P2-P8)
    virtual void SetParameter(uint8_t index, float value) = 0;
    
    // Reset engine state
    virtual void Reset() {
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
    }

protected:
    // Sample rate (set at Init)
    float sample_rate_ = 48000.0f;
    
    // Thread-safe parameters (volatile for interrupt safety)
    // Main loop writes to _target, audio callback reads smoothed values
    volatile float freq_hz_ = 1.0f;
    volatile float freq_hz_target_ = 1.0f;
    
    // Dual independent phases
    volatile float audio_phase_ = 0.0f;           // Audio runs at full speed
    volatile float visual_phase_ = 0.0f;          // Visual runs at slowdown speed
    volatile float audio_phase_increment_ = 0.0f;
    volatile float visual_phase_increment_ = 0.0f;
    
    // Pure calculation method - takes phase as parameter
    virtual PhysicsPoint CalculatePoint(float phase) = 0;
    
    // Parameter smoothing - override in derived classes for engine-specific parameters
    // Default implementation smooths frequency only
    virtual void SmoothParameters() {
        // Interpolate frequency (zipper-free pitch changes)
        freq_hz_ += (freq_hz_target_ - freq_hz_) * PARAM_SMOOTH_COEFF;
        
        // Update phase increments based on smoothed frequency
        audio_phase_increment_ = 2.0f * M_PI * freq_hz_ / sample_rate_;
        visual_phase_increment_ = 2.0f * M_PI * freq_hz_ / (1000.0f * VISUAL_SLOWDOWN_FACTOR);
    }
    
    // Helper: update both phase increments (called by SetFrequency)
    void UpdatePhaseIncrements() {
        // Audio: full speed at sample_rate (96 kHz)
        audio_phase_increment_ = 2.0f * M_PI * freq_hz_target_ / sample_rate_;
        // Visual: runs at 1 kHz with slowdown factor
        visual_phase_increment_ = 2.0f * M_PI * freq_hz_target_ / (1000.0f * VISUAL_SLOWDOWN_FACTOR);
    }
    
    // Helper: advance phase (takes volatile phase by reference for thread safety)
    void AdvancePhase(volatile float& phase, float phase_increment) {
        phase += phase_increment;
        if (phase >= 2.0f * M_PI) {
            phase -= 2.0f * M_PI;
        }
    }
    
    // Helper: constrain value
    float Constrain(float value, float min_val, float max_val) {
        if (value < min_val) return min_val;
        if (value > max_val) return max_val;
        return value;
    }
};

