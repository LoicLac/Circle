#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Parameter definitions for Trochoid Engine (P2-P8)
static const ParameterDef TROCHOID_PARAMS[7] = {
    {"K Ratio",     0.5f,  16.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"Aspect XY",   0.25f, 4.0f,  1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"Delta",       0.0f,  2.0f,  0.5f,  ParamScale::LINEAR, ""},
    {"Morph",      -1.0f,  1.0f,  1.0f,  ParamScale::LINEAR, ""},  // Centered bipolar
    {"Q Snap",      0.0f,  1.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Teeth Depth", 0.0f,  1.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Ratio Drift", 0.0f,  0.3f,  0.0f,  ParamScale::LINEAR, ""}
};

// Trochoid Engine (Epitrochoid/Hypotrochoid)
// P1: frot (0.1-400 Hz)
// P2: k ratio (0.5-16)
// P3: Aspect XY (0.25-4)
// P4: delta offset (0-2)
// P5: morph epi/hypo (-1 to +1)
// P6: Q snap (0-1)
// P7: teeth depth (0-1)
// P8: ratio-drift (0-0.3)
class TrochoideEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        k_ratio_ = k_ratio_target_ = 1.0f;
        aspect_xy_ = aspect_xy_target_ = 1.0f;
        delta_ = delta_target_ = 0.5f;
        morph_s_ = morph_s_target_ = 1.0f;
        
        UpdatePhaseIncrements();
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
        
        point.x = R_plus_sr * cosf(phase) - d * cosf(k_ratio_ * phase);
        point.y = R_plus_sr * sinf(phase) - d * sinf(k_ratio_ * phase);
        
        // Pure aspect scaling - no normalization
        point.x *= aspect_xy_;
        
        return point;
    }
    
    void SetFrequency(float freq_hz) override {
        freq_hz_target_ = freq_hz;  // No clamping - input decides range
        UpdatePhaseIncrements();
    }
    
    void SetParameter(uint8_t index, float mapped_value) override {
        switch(index) {
            case 1: k_ratio_target_ = mapped_value; break;
            case 2: aspect_xy_target_ = mapped_value; break;
            case 3: delta_target_ = mapped_value; break;
            case 4: morph_s_target_ = mapped_value; break;
            case 5: /* q snap - not used */ break;
            case 6: /* teeth depth - not used */ break;
            case 7: /* ratio drift - not used */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        k_ratio_ += (k_ratio_target_ - k_ratio_) * PARAM_SMOOTH_COEFF;
        aspect_xy_ += (aspect_xy_target_ - aspect_xy_) * PARAM_SMOOTH_COEFF;
        delta_ += (delta_target_ - delta_) * PARAM_SMOOTH_COEFF;
        morph_s_ += (morph_s_target_ - morph_s_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float k_ratio_ = 1.0f;
    volatile float aspect_xy_ = 1.0f;
    volatile float delta_ = 0.5f;
    volatile float morph_s_ = 1.0f;
    
    volatile float k_ratio_target_ = 1.0f;
    volatile float aspect_xy_target_ = 1.0f;
    volatile float delta_target_ = 0.5f;
    volatile float morph_s_target_ = 1.0f;
};

