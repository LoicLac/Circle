#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"

// Clamping control: 1 = enable radius clamping, 0 = pure math (no clamp)
#define SUPERFORMULA_ENABLE_CLAMPING 0

// Parameter definitions for Superformula Engine (P2-P8)
static const ParameterDef SUPERFORMULA_PARAMS[7] = {
    {"M Petals",    1.0f,  24.0f, 1.0f,  ParamScale::LINEAR, ""},
    {"XY Balance",  0.1f,  10.0f, 1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"N1",          0.3f,  16.0f, 1.0f,  ParamScale::LOG_FROM_MIN, ""},
    {"N2",          0.3f,  16.0f, 1.0f,  ParamScale::LOG_FROM_MIN, ""},
    {"N3",          0.3f,  16.0f, 1.0f,  ParamScale::LOG_FROM_MIN, ""},
    {"Teeth Depth", 0.0f,  1.0f,  0.0f,  ParamScale::LINEAR, ""},
    {"Time Warp",   0.0f,  0.5f,  0.0f,  ParamScale::LINEAR, ""}
};

// Superformula Engine (Gielis)
// P1: frot (0.1-400 Hz)
// P2: m petals (1-24)
// P3: XY Balance (0.1-10)
// P4: n1 (0.3-16, log)
// P5: n2 (0.3-16, log)
// P6: n3 (0.3-16, log)
// P7: teeth depth (0-1)
// P8: time-warp (0-0.5)
class SuperformulaEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        m_petals_ = m_petals_target_ = 1.0f;
        xy_balance_ = xy_balance_target_ = 1.0f;
        n1_ = n1_target_ = 1.0f;
        n2_ = n2_target_ = 1.0f;
        n3_ = n3_target_ = 1.0f;
        a_ = a_target_ = 1.0f;
        b_ = b_target_ = 1.0f;
        
        UpdatePhaseIncrements();
    }
    
    const ParameterDef* GetParameterDefs() const override { return SUPERFORMULA_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // r(theta) = (|cos(m*theta/4)/a|^n2 + |sin(m*theta/4)/b|^n3)^(-1/n1)
        float m_theta_4 = m_petals_ * phase / 4.0f;
        float cos_term = fabsf(cosf(m_theta_4) / a_);
        float sin_term = fabsf(sinf(m_theta_4) / b_);
        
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
        switch(index) {
            case 1: m_petals_target_ = mapped_value; break;
            case 2: xy_balance_target_ = mapped_value; break;
            case 3: n1_target_ = mapped_value; break;
            case 4: n2_target_ = mapped_value; break;
            case 5: n3_target_ = mapped_value; break;
            case 6: /* teeth depth - not used */ break;
            case 7: /* time warp - not used */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        m_petals_ += (m_petals_target_ - m_petals_) * PARAM_SMOOTH_COEFF;
        xy_balance_ += (xy_balance_target_ - xy_balance_) * PARAM_SMOOTH_COEFF;
        n1_ += (n1_target_ - n1_) * PARAM_SMOOTH_COEFF;
        n2_ += (n2_target_ - n2_) * PARAM_SMOOTH_COEFF;
        n3_ += (n3_target_ - n3_) * PARAM_SMOOTH_COEFF;
        a_ += (a_target_ - a_) * PARAM_SMOOTH_COEFF;
        b_ += (b_target_ - b_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float m_petals_ = 1.0f;
    volatile float xy_balance_ = 1.0f;
    volatile float n1_ = 1.0f;
    volatile float n2_ = 1.0f;
    volatile float n3_ = 1.0f;
    volatile float a_ = 1.0f;
    volatile float b_ = 1.0f;
    
    volatile float m_petals_target_ = 1.0f;
    volatile float xy_balance_target_ = 1.0f;
    volatile float n1_target_ = 1.0f;
    volatile float n2_target_ = 1.0f;
    volatile float n3_target_ = 1.0f;
    volatile float a_target_ = 1.0f;
    volatile float b_target_ = 1.0f;
};

