#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Parameter definitions for Lissajous Engine (P2-P8)
static const ParameterDef LISSAJOUS_PARAMS[7] = {
    {"Alpha",      1.0f,   16.0f,  1.0f,      ParamScale::LINEAR, ""},            // P2
    {"Aspect XY",  0.25f,  4.0f,   1.0f,      ParamScale::EXPONENTIAL_CENTERED, ""}, // P3
    {"Beta",       1.0f,   16.0f,  1.0f,      ParamScale::LINEAR, ""},            // P4
    {"Delta Phi",  0.0f,   M_PI,   M_PI/2.0f, ParamScale::LINEAR, "rad"},         // P5
    {"Detune",    -0.05f,  0.05f,  0.0f,      ParamScale::LINEAR, ""},            // P6 (centered bipolar)
    {"Q Snap",     0.0f,   1.0f,   0.0f,      ParamScale::LINEAR, ""},            // P7
    {"Tang Mix",   0.0f,   1.0f,   0.0f,      ParamScale::LINEAR, ""}             // P8
};

// Lissajous Engine
// P1: frot (0.1-400 Hz)
// P2: alpha (1-16)
// P3: Aspect XY (0.25-4)
// P4: beta (1-16)
// P5: delta_phi (0-PI)
// P6: detune (-0.05 to 0.05)
// P7: Q snap (0-1)
// P8: tangential mix (0-1) - NOT USED for XY output
class LissajousEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        // Initialize both current and target parameters
        alpha_ = alpha_target_ = 1.0f;
        beta_ = beta_target_ = 1.0f;
        aspect_xy_ = aspect_xy_target_ = 1.0f;
        delta_phi_ = delta_phi_target_ = M_PI / 2.0f;
        detune_ = detune_target_ = 0.0f;
        
        UpdatePhaseIncrements();
    }
    
    const ParameterDef* GetParameterDefs() const override { return LISSAJOUS_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // x(t) = A * sin(alpha * theta + phi_x)
        // y(t) = B * sin(beta * theta + phi_y)
        float alpha_smooth = alpha_ + detune_;
        float beta_smooth = beta_;
        
        point.x = sinf(alpha_smooth * phase);
        point.y = sinf(beta_smooth * phase + delta_phi_);
        
        // Pure aspect scaling - no normalization
        point.x *= aspect_xy_;
        
        return point;
    }
    
    void SetFrequency(float freq_hz) override {
        freq_hz_target_ = freq_hz;  // No clamping - input decides range
        UpdatePhaseIncrements();
    }
    
    void SetParameter(uint8_t index, float mapped_value) override {
        // Write to target parameters (main loop at ~1 kHz)
        switch(index) {
            case 1: alpha_target_ = mapped_value; break;
            case 2: aspect_xy_target_ = mapped_value; break;
            case 3: beta_target_ = mapped_value; break;
            case 4: delta_phi_target_ = mapped_value; break;
            case 5: detune_target_ = mapped_value; break;
            case 6: /* q_snap - not stored */ break;
            case 7: /* tang_mix - not used */ break;
        }
    }

protected:
    // Override parameter smoothing for engine-specific parameters
    void SmoothParameters() override {
        // Call base class to smooth frequency
        DSPEngine::SmoothParameters();
        
        // Smooth engine-specific parameters
        alpha_ += (alpha_target_ - alpha_) * PARAM_SMOOTH_COEFF;
        beta_ += (beta_target_ - beta_) * PARAM_SMOOTH_COEFF;
        aspect_xy_ += (aspect_xy_target_ - aspect_xy_) * PARAM_SMOOTH_COEFF;
        delta_phi_ += (delta_phi_target_ - delta_phi_) * PARAM_SMOOTH_COEFF;
        detune_ += (detune_target_ - detune_) * PARAM_SMOOTH_COEFF;
    }

private:
    // Smoothed parameters (read by audio callback)
    volatile float alpha_ = 1.0f;
    volatile float beta_ = 1.0f;
    volatile float aspect_xy_ = 1.0f;
    volatile float delta_phi_ = M_PI / 2.0f;
    volatile float detune_ = 0.0f;
    
    // Target parameters (written by main loop)
    volatile float alpha_target_ = 1.0f;
    volatile float beta_target_ = 1.0f;
    volatile float aspect_xy_target_ = 1.0f;
    volatile float delta_phi_target_ = M_PI / 2.0f;
    volatile float detune_target_ = 0.0f;
};

