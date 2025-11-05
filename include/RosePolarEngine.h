#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Compile-time output scale factor for amplitude normalization
static constexpr float ROSE_POLAR_SCALE_FACTOR = 0.8f;

// Parameter definitions for Rose Polar Engine (P2-P8)
static const ParameterDef ROSE_PARAMS[6] = {
    {"K Petals",    1.0f, 32.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"Gamma",       0.01f, 100.0f,1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"Unused",      0.0f,  0.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Unused",      0.0f,  0.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Unused",      0.0f,  0.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Gain",        0.0f,  1.0f,  0.5f,  ParamScale::LINEAR, ""}
};

// Parameter slots
// P1: Frequency
// P2: K Petals (mapped)
// P3: Gamma (mapped)
// P4: Unmapped
// P5: Unmapped
// P6: Unmapped
// P7: Gain (handled globally)
class RosePolarEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        xy_balance_ = 0.5f;
        k_petals_ = k_petals_target_ = 1.0f;
        gamma_ = gamma_target_ = 1.0f;
        
        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }
    
    const ParameterDef* GetParameterDefs() const override { return ROSE_PARAMS; }
    uint8_t GetParameterCount() const override { return 6; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // r(t) = R * sgn(cos(k*t)) * |cos(k*t)|^gamma
        float kt = k_petals_ * phase;
        float cos_kt = cosf(kt);
        float sgn = (cos_kt >= 0.0f) ? 1.0f : -1.0f;
        float r = sgn * powf(fabsf(cos_kt), gamma_);

#if ANALYTIC_NORMALIZATION_ENABLE
        r *= ROSE_POLAR_SCALE_FACTOR;
#endif
        
        point.x = r * cosf(phase);
        point.y = r * sinf(phase);
        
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
            case 1: k_petals_target_ = mapped_value; break;
            case 2: gamma_target_ = mapped_value; break;
            case 3: /* not mapped */ break;
            case 4: /* not mapped */ break;
            case 5: /* not mapped */ break;
            case 6: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        k_petals_ += (k_petals_target_ - k_petals_) * PARAM_SMOOTH_COEFF;
        gamma_ += (gamma_target_ - gamma_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float k_petals_ = 1.0f;
    volatile float xy_balance_ = 0.5f;
    volatile float gamma_ = 1.0f;
    
    volatile float k_petals_target_ = 1.0f;
    volatile float gamma_target_ = 1.0f;
};
