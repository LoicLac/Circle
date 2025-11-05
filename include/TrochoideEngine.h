#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Compile-time output scale factor for amplitude normalization
static constexpr float TROCHOIDE_SCALE_FACTOR = 0.33f;

// Parameter definitions for Trochoid Engine (P2-P8)
static const ParameterDef TROCHOID_PARAMS[6] = {
    {"K Ratio",     0.1f,  32.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"Delta",       -10.0f,  40.0f,  0.5f,  ParamScale::LINEAR, ""},
    {"Morph",      -1.0f,   1.0f,   1.0f,  ParamScale::LINEAR, ""},
    {"Unused",      0.0f,   0.0f,   0.0f,  ParamScale::LINEAR, ""},
    {"Unused",      0.0f,   0.0f,   0.0f,  ParamScale::LINEAR, ""},
    {"Gain",        0.0f,   1.0f,   0.5f,  ParamScale::LINEAR, ""}
};

// Parameter slots
// P1: Frequency
// P2: K Ratio (mapped)
// P3: Delta (mapped)
// P4: Morph (mapped)
// P5: Unmapped
// P6: Unmapped
// P7: Gain (handled globally)
class TrochoideEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        xy_balance_ = 0.5f;
        k_ratio_ = k_ratio_target_ = 1.0f;
        delta_ = delta_target_ = 0.5f;
        morph_s_ = morph_s_target_ = 1.0f;
        
        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }
    
    const ParameterDef* GetParameterDefs() const override { return TROCHOID_PARAMS; }
    uint8_t GetParameterCount() const override { return 6; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // x(theta) = (R + s*r)*cos(theta) - d*cos(k*theta)
        // y(theta) = (R + s*r)*sin(theta) - d*sin(k*theta)
        float R = 1.0f;
        float r = 1.0f / fmaxf(k_ratio_, 0.5f);  // Prevent division issues
        float d = delta_ * r;
        float s = morph_s_;
        
        float R_plus_sr = R + s * r;
        
        float base_x = R_plus_sr * cosf(phase) - d * cosf(k_ratio_ * phase);
        float base_y = R_plus_sr * sinf(phase) - d * sinf(k_ratio_ * phase);

#if ANALYTIC_NORMALIZATION_ENABLE
        float mag = sqrtf(base_x * base_x + base_y * base_y);
        if (mag > 0.0f) {
            float scaled_mag = mag * TROCHOIDE_SCALE_FACTOR;
            float scale = scaled_mag / mag;
            point.x = base_x * scale;
            point.y = base_y * scale;
        } else {
            point.x = 0.0f;
            point.y = 0.0f;
        }
#else
        point.x = base_x;
        point.y = base_y;
#endif
        
        // Apply XY Balance
        float x_scale = sqrtf(0.5f);
        float y_scale = 1.0f / x_scale;
        point.x *= x_scale;
        point.y *= y_scale;
        
        return point;
    }
    
    void SetFrequency(float freq_hz) override {
        freq_hz_target_ = freq_hz;  // No clamping - input decides range
        UpdatePhaseIncrements();
    }
    
    void SetParameter(uint8_t index, float mapped_value) override {
        switch (index) {
            case 1: k_ratio_target_ = mapped_value; break;
            case 2: delta_target_ = mapped_value; break;
            case 3: morph_s_target_ = mapped_value; break;
            case 4: /* not mapped */ break;
            case 5: /* not mapped */ break;
            case 6: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        k_ratio_ += (k_ratio_target_ - k_ratio_) * PARAM_SMOOTH_COEFF;
        delta_ += (delta_target_ - delta_) * PARAM_SMOOTH_COEFF;
        morph_s_ += (morph_s_target_ - morph_s_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float k_ratio_ = 1.0f;
    volatile float xy_balance_ = 0.5f;
    volatile float delta_ = 0.5f;
    volatile float morph_s_ = 1.0f;
    
    volatile float k_ratio_target_ = 1.0f;
    volatile float delta_target_ = 0.5f;
    volatile float morph_s_target_ = 1.0f;
};
