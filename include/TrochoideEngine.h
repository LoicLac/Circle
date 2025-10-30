#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Parameter definitions for Trochoid Engine (P2-P8)
static const ParameterDef TROCHOID_PARAMS[7] = {
    {"XY Balance",  0.1f,  10.0f, 1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"K Ratio",     0.1f,  32.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"Delta",       -10.0f,  40.0f,  0.5f,  ParamScale::LINEAR, ""},
    {"Morph",      -1.0f,   1.0f,   1.0f,  ParamScale::LINEAR, ""},
    {"Unused",      0.0f,   0.0f,   0.0f,  ParamScale::LINEAR, ""},
    {"Unused",      0.0f,   0.0f,   0.0f,  ParamScale::LINEAR, ""},
    {"Gain",        0.0f,   1.0f,   0.5f,  ParamScale::LINEAR, ""}
};

// Parameter slots
// P1: Frequency
// P2: XY Balance (mapped)
// P3: K Ratio (mapped)
// P4: Delta (mapped)
// P5: Morph (mapped)
// P6: Unmapped
// P7: Unmapped
// P8: Gain (handled globally)
class TrochoideEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        xy_balance_ = xy_balance_target_ = 1.0f;
        k_ratio_ = k_ratio_target_ = 1.0f;
        delta_ = delta_target_ = 0.5f;
        morph_s_ = morph_s_target_ = 1.0f;
        
        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }
    
    const ParameterDef* GetParameterDefs() const override { return TROCHOID_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }
    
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

#if TROCHOIDE_AUTONORM_ENABLE
        float norm = fabsf(R_plus_sr) + fabsf(d);
        if (norm < 1e-4f) {
            norm = 1.0f;
        }
        float inv_norm = 1.0f / norm;
        point.x = base_x * inv_norm;
        point.y = base_y * inv_norm;
#else
        point.x = base_x;
        point.y = base_y;
#endif
        
        // Apply XY Balance
        float x_scale = sqrtf(xy_balance_);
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
            case 1: xy_balance_target_ = mapped_value; break;
            case 2: k_ratio_target_ = mapped_value; break;
            case 3: delta_target_ = mapped_value; break;
            case 4: morph_s_target_ = mapped_value; break;
            case 5: /* not mapped */ break;
            case 6: /* not mapped */ break;
            case 7: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        xy_balance_ += (xy_balance_target_ - xy_balance_) * PARAM_SMOOTH_COEFF;
        k_ratio_ += (k_ratio_target_ - k_ratio_) * PARAM_SMOOTH_COEFF;
        delta_ += (delta_target_ - delta_) * PARAM_SMOOTH_COEFF;
        morph_s_ += (morph_s_target_ - morph_s_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float k_ratio_ = 1.0f;
    volatile float xy_balance_ = 1.0f;
    volatile float delta_ = 0.5f;
    volatile float morph_s_ = 1.0f;
    
    volatile float k_ratio_target_ = 1.0f;
    volatile float xy_balance_target_ = 1.0f;
    volatile float delta_target_ = 0.5f;
    volatile float morph_s_target_ = 1.0f;
};
