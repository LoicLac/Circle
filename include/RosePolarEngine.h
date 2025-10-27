#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Parameter definitions for Rose Polar Engine (P2-P8)
static const ParameterDef ROSE_PARAMS[7] = {
    {"K Petals",    1.0f,  24.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"XY Balance",  0.1f,  10.0f, 1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"Gamma",       0.5f,  4.0f,  1.0f,  ParamScale::LINEAR, ""},
    {"Teeth Depth", 0.0f,  1.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Teeth Dens",  1.0f,  32.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"Time Warp",   0.0f,  0.5f,  0.0f,  ParamScale::LINEAR, ""},
    {"Tang Mix",    0.0f,  1.0f,  0.0f,  ParamScale::LINEAR, ""}
};

// Rose Polar Engine
// P1: frot (0.1-400 Hz)
// P2: k petals (1-24)
// P3: XY Balance (0.1-10)
// P4: gamma acuity (0.5-4.0)
// P5: teeth depth (0-1)
// P6: teeth density (1-32)
// P7: time-warp lobes (0-0.5)
// P8: tangential mix - NOT USED
class RosePolarEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        k_petals_ = k_petals_target_ = 1.0f;
        xy_balance_ = xy_balance_target_ = 1.0f;
        gamma_ = gamma_target_ = 1.0f;
        
        UpdatePhaseIncrements();
    }
    
    const ParameterDef* GetParameterDefs() const override { return ROSE_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // r(t) = R * sgn(cos(k*t)) * |cos(k*t)|^gamma
        float kt = k_petals_ * phase;
        float cos_kt = cosf(kt);
        float sgn = (cos_kt >= 0.0f) ? 1.0f : -1.0f;
        float r = sgn * powf(fabsf(cos_kt), gamma_);
        
        point.x = r * cosf(phase);
        point.y = r * sinf(phase);
        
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
        switch(index) {
            case 1: k_petals_target_ = mapped_value; break;
            case 2: xy_balance_target_ = mapped_value; break;
            case 3: gamma_target_ = mapped_value; break;
            case 4: /* teeth depth - not used */ break;
            case 5: /* teeth density - not used */ break;
            case 6: /* time warp - not used */ break;
            case 7: /* tang mix - not used */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        k_petals_ += (k_petals_target_ - k_petals_) * PARAM_SMOOTH_COEFF;
        xy_balance_ += (xy_balance_target_ - xy_balance_) * PARAM_SMOOTH_COEFF;
        gamma_ += (gamma_target_ - gamma_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float k_petals_ = 1.0f;
    volatile float xy_balance_ = 1.0f;
    volatile float gamma_ = 1.0f;
    
    volatile float k_petals_target_ = 1.0f;
    volatile float xy_balance_target_ = 1.0f;
    volatile float gamma_target_ = 1.0f;
};

