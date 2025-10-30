#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Clamping control: 1 = enable radius clamping, 0 = pure math (no clamp)
#define SUPERFORMULA_ENABLE_CLAMPING 0

// Parameter definitions for Superformula Engine (P2-P8)
static const ParameterDef SUPERFORMULA_PARAMS[7] = {
    {"XY Balance",  0.1f,  10.0f, 1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"M Petals",    1.0f,  24.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"N1",          0.3f,  16.0f, 1.0f,  ParamScale::LOG_FROM_MIN, ""},
    {"N2",          0.3f,  16.0f, 1.0f,  ParamScale::LOG_FROM_MIN, ""},
    {"N3",          0.3f,  16.0f, 1.0f,  ParamScale::LOG_FROM_MIN, ""},
    {"Unused",      0.0f,  0.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Gain",        0.0f,  1.0f,  0.5f,  ParamScale::LINEAR, ""}
};

// Parameter slots
// P1: Frequency
// P2: XY Balance (mapped)
// P3: M Petals (mapped)
// P4: N1 (mapped)
// P5: N2 (mapped)
// P6: N3 (mapped)
// P7: Unmapped
// P8: Gain (handled globally)
class SuperformulaEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        xy_balance_ = xy_balance_target_ = 1.0f;
        m_petals_ = m_petals_target_ = 1.0f;
        n1_ = n1_target_ = 1.0f;
        n2_ = n2_target_ = 1.0f;
        n3_ = n3_target_ = 1.0f;
        
        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }
    
    const ParameterDef* GetParameterDefs() const override { return SUPERFORMULA_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // r(theta) = (|cos(m*theta/4)/a|^n2 + |sin(m*theta/4)/b|^n3)^(-1/n1)
        float m_theta_4 = m_petals_ * phase / 4.0f;
        float cos_term = fabsf(cosf(m_theta_4));
        float sin_term = fabsf(sinf(m_theta_4));
        
        float r = powf(powf(cos_term, n2_) + powf(sin_term, n3_), -1.0f / n1_);
        
        // Optional safety clamp (controlled by .ini flag)
#ifndef ENABLE_SUPERFORMULA_CLAMP
#define ENABLE_SUPERFORMULA_CLAMP 1
#endif
#if ENABLE_SUPERFORMULA_CLAMP
        r = Constrain(r, 0.01f, 5.0f);  // Prevent extreme values
#endif
        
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
        switch (index) {
            case 1: xy_balance_target_ = mapped_value; break;
            case 2: m_petals_target_ = mapped_value; break;
            case 3: n1_target_ = mapped_value; break;
            case 4: n2_target_ = mapped_value; break;
            case 5: n3_target_ = mapped_value; break;
            case 6: /* not mapped */ break;
            case 7: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        xy_balance_ += (xy_balance_target_ - xy_balance_) * PARAM_SMOOTH_COEFF;
        m_petals_ += (m_petals_target_ - m_petals_) * PARAM_SMOOTH_COEFF;
        n1_ += (n1_target_ - n1_) * PARAM_SMOOTH_COEFF;
        n2_ += (n2_target_ - n2_) * PARAM_SMOOTH_COEFF;
        n3_ += (n3_target_ - n3_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float xy_balance_ = 1.0f;
    volatile float m_petals_ = 1.0f;
    volatile float n1_ = 1.0f;
    volatile float n2_ = 1.0f;
    volatile float n3_ = 1.0f;
    
    volatile float xy_balance_target_ = 1.0f;
    volatile float m_petals_target_ = 1.0f;
    volatile float n1_target_ = 1.0f;
    volatile float n2_target_ = 1.0f;
    volatile float n3_target_ = 1.0f;
};
