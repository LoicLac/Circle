#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"
#include <cmath>

// Parameter definitions for Superformula Cascade Engine (P2-P8)
static const ParameterDef SUPERFORMULA_CASCADE_PARAMS[7] = {
    {"XY Balance",   0.1f,  10.0f,  1.0f,  ParamScale::EXPONENTIAL_CENTERED, ""},
    {"Base M",       0.1f,  32.0f,  6.0f,  ParamScale::LINEAR, ""},
    {"Base Sharp",   0.1f,  32.0f,  1.5f,  ParamScale::LOG_FROM_MIN, ""},
    {"Cascade M",    0.1f,  96.0f,  18.0f, ParamScale::LINEAR, ""},
    {"Warp Depth",   0.0f,  22.0f,  2.0f,  ParamScale::LINEAR, ""},
    {"Cascade Mix",  0.0f,  1.0f,   0.5f,  ParamScale::LINEAR, ""},
    {"Gain",         0.0f,  1.0f,   0.5f,  ParamScale::LINEAR, ""}
};

// Superformula Cascade Engine
// P1: Frequency
// P2: XY Balance
// P3: Base M (petal count of primary superformula)
// P4: Base Sharp (controls n exponents)
// P5: Cascade M (petal multiplier of secondary superformula)
// P6: Warp Depth (phase distortion amplitude)
// P7: Cascade Mix (blend between base and cascaded formulas)
// P8: Gain (handled globally)
class SuperformulaCascadeEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;

        xy_balance_ = xy_balance_target_ = 1.0f;
        base_m_ = base_m_target_ = 6.0f;
        base_sharp_ = base_sharp_target_ = 1.5f;
        cascade_m_ = cascade_m_target_ = 18.0f;
        warp_depth_ = warp_depth_target_ = 2.0f;
        cascade_mix_ = cascade_mix_target_ = 0.5f;

        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }

    const ParameterDef* GetParameterDefs() const override { return SUPERFORMULA_CASCADE_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }

    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;

        float base_m = fmaxf(0.1f, base_m_);
        float base_n = fmaxf(0.15f, base_sharp_);
        float cascade_m = fmaxf(0.1f, cascade_m_);
        float warp = fmaxf(0.0f, warp_depth_);
        float mix = Constrain(cascade_mix_, 0.0f, 1.0f);

        float cascade_n = Constrain(base_n * (1.0f + 3.0f * mix + 0.15f * warp), 0.15f, 32.0f);

        float r1 = ComputeSuperformula(phase, base_m, base_n, base_n, base_n);

        float mod_rate = 1.0f + 0.35f * warp;
        float mod_freq = 0.5f + 0.25f * cascade_m;
        float theta2 = phase * mod_rate + warp * 0.3f * sinf(phase * mod_freq);
        float r2 = ComputeSuperformula(theta2, cascade_m, cascade_n, cascade_n, cascade_n);

        float radius = (1.0f - mix) * r1 + mix * r2;
        radius = Constrain(radius, 0.0f, 8.0f);

        float x = radius * cosf(phase);
        float y = radius * sinf(phase);

        float x_scale = sqrtf(xy_balance_);
        float y_scale = 1.0f / x_scale;
        point.x = x * x_scale;
        point.y = y * y_scale;

        return point;
    }

    void SetFrequency(float freq_hz) override {
        freq_hz_target_ = freq_hz;
        UpdatePhaseIncrements();
    }

    void SetParameter(uint8_t index, float mapped_value) override {
        switch (index) {
            case 1: xy_balance_target_ = mapped_value; break;
            case 2: base_m_target_ = mapped_value; break;
            case 3: base_sharp_target_ = mapped_value; break;
            case 4: cascade_m_target_ = mapped_value; break;
            case 5: warp_depth_target_ = mapped_value; break;
            case 6: cascade_mix_target_ = mapped_value; break;
            case 7: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        xy_balance_ += (xy_balance_target_ - xy_balance_) * PARAM_SMOOTH_COEFF;
        base_m_ += (base_m_target_ - base_m_) * PARAM_SMOOTH_COEFF;
        base_sharp_ += (base_sharp_target_ - base_sharp_) * PARAM_SMOOTH_COEFF;
        cascade_m_ += (cascade_m_target_ - cascade_m_) * PARAM_SMOOTH_COEFF;
        warp_depth_ += (warp_depth_target_ - warp_depth_) * PARAM_SMOOTH_COEFF;
        cascade_mix_ += (cascade_mix_target_ - cascade_mix_) * PARAM_SMOOTH_COEFF;
    }

private:
    static float ComputeSuperformula(float theta, float m, float n1, float n2, float n3) {
        const float a = 1.0f;
        const float b = 1.0f;
        const float half_pi = static_cast<float>(M_PI) / 2.0f;

        float t = m * theta / 4.0f;
        float cos_t = cosf(t);
        float sin_t = sinf(t);

        float term1 = powf(fabsf(cos_t / a), n2);
        float term2 = powf(fabsf(sin_t / b), n3);
        float inner = term1 + term2;

        inner = fmaxf(inner, 1e-6f);
        return powf(inner, -1.0f / n1);
    }

    volatile float xy_balance_ = 1.0f;
    volatile float base_m_ = 6.0f;
    volatile float base_sharp_ = 1.5f;
    volatile float cascade_m_ = 18.0f;
    volatile float warp_depth_ = 2.0f;
    volatile float cascade_mix_ = 0.5f;

    volatile float xy_balance_target_ = 1.0f;
    volatile float base_m_target_ = 6.0f;
    volatile float base_sharp_target_ = 1.5f;
    volatile float cascade_m_target_ = 18.0f;
    volatile float warp_depth_target_ = 2.0f;
    volatile float cascade_mix_target_ = 0.5f;
};
