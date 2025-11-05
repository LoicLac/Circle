#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"
#include <math.h>

// Compile-time output scale factor for amplitude normalization
static constexpr float HARMONIC_XY_SCALE_FACTOR = 1.0f;

// Parameter definitions for Harmonic XY Engine (P2-P8)
static const ParameterDef HARMONIC_PARAMS[6] = {
    {"Alpha",      1.0f,   16.0f,  1.0f,  ParamScale::LINEAR, ""},
    {"Beta",       1.0f,   16.0f,  1.0f,  ParamScale::LINEAR, ""},
    {"A2/A1",      0.0f,   1.0f,   0.0f,  ParamScale::LINEAR, ""},
    {"B2/B1",      0.0f,   1.0f,   0.0f,  ParamScale::LINEAR, ""},
    {"Phi Diff",   0.0f,   2*M_PI, 0.0f,  ParamScale::LINEAR, "rad"},
    {"Gain",       0.0f,   1.0f,   0.5f,  ParamScale::LINEAR, ""}
};

// Parameter slots
// P1: Frequency
// P2: Alpha (mapped)
// P3: Beta (mapped)
// P4: A2/A1 (mapped)
// P5: B2/B1 (mapped)
// P6: Phi Diff (mapped)
// P7: Gain (handled globally)
class HarmonicXYEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        
        // Initialize both current and target parameters
        xy_balance_ = 0.5f;
        alpha_ = alpha_target_ = 1.0f;
        beta_ = beta_target_ = 1.0f;
        a2_a1_ = a2_a1_target_ = 0.0f;
        b2_b1_ = b2_b1_target_ = 0.0f;
        phi_diff_ = phi_diff_target_ = 0.0f;
        
        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }
    
    const ParameterDef* GetParameterDefs() const override { return HARMONIC_PARAMS; }
    uint8_t GetParameterCount() const override { return 6; }
    
    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;
        
        // x(theta) = A1*sin(alpha*theta) + A2*sin(2*alpha*theta + phi_x)
        // y(theta) = B1*sin(beta*theta) + B2*sin(2*beta*theta + phi_y)
        float amp_x1 = 1.0f;
        float amp_x2 = a2_a1_;
        float amp_y1 = 1.0f;
        float amp_y2 = b2_b1_;
        
#if ANALYTIC_NORMALIZATION_ENABLE
        float x = amp_x1 * sinf(alpha_ * phase) + amp_x2 * sinf(2.0f * alpha_ * phase + phi_diff_);
        float y = amp_y1 * sinf(beta_ * phase) + amp_y2 * sinf(2.0f * beta_ * phase);

        float mag = sqrtf(x * x + y * y);
        if (mag > 0.0f) {
            float scaled_mag = mag * HARMONIC_XY_SCALE_FACTOR;
            float scale = scaled_mag / mag;
            point.x = x * scale;
            point.y = y * scale;
        } else {
            point.x = 0.0f;
            point.y = 0.0f;
        }
#else
        // Keep harmonic balance factor (prevents 2nd harmonic from dominating)
        float norm_factor = 1.0f / (1.0f + fmaxf(amp_x2, amp_y2));
        
        point.x = (amp_x1 * sinf(alpha_ * phase) + amp_x2 * sinf(2.0f * alpha_ * phase + phi_diff_)) * norm_factor;
        point.y = (amp_y1 * sinf(beta_ * phase) + amp_y2 * sinf(2.0f * beta_ * phase)) * norm_factor;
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
            case 1: alpha_target_ = mapped_value; break;
            case 2: beta_target_ = mapped_value; break;
            case 3: a2_a1_target_ = mapped_value; break;
            case 4: b2_b1_target_ = mapped_value; break;
            case 5: phi_diff_target_ = mapped_value; break;
            case 6: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        alpha_ += (alpha_target_ - alpha_) * PARAM_SMOOTH_COEFF;
        beta_ += (beta_target_ - beta_) * PARAM_SMOOTH_COEFF;
        a2_a1_ += (a2_a1_target_ - a2_a1_) * PARAM_SMOOTH_COEFF;
        b2_b1_ += (b2_b1_target_ - b2_b1_) * PARAM_SMOOTH_COEFF;
        phi_diff_ += (phi_diff_target_ - phi_diff_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float alpha_ = 1.0f;
    volatile float beta_ = 1.0f;
    volatile float xy_balance_ = 0.5f;
    volatile float a2_a1_ = 0.0f;
    volatile float b2_b1_ = 0.0f;
    volatile float phi_diff_ = 0.0f;
    
    volatile float alpha_target_ = 1.0f;
    volatile float beta_target_ = 1.0f;
    volatile float a2_a1_target_ = 0.0f;
    volatile float b2_b1_target_ = 0.0f;
    volatile float phi_diff_target_ = 0.0f;
};
