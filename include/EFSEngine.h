#pragma once
#include "DSPEngine.h"
#include "ParameterMap.h"
#include <cmath>

// Parameter definitions for Elliptic Fourier Series Engine (P2-P8)
static const ParameterDef EFS_PARAMS[7] = {
    {"XY Balance", 0.1f, 10.0f, 1.0f, ParamScale::EXPONENTIAL_CENTERED, ""},
    {"H1 Level",   0.0f, 1.0f, 2.8f, ParamScale::LINEAR, ""},
    {"H2 Level",   0.0f, 1.0f, 0.9f, ParamScale::LINEAR, ""},
    {"H3 Level",   0.0f, 1.0f, 1.2f, ParamScale::LINEAR, ""},
    {"Phase Warp", 0.5f, 2.0f, 1.0f, ParamScale::LINEAR, ""},
    {"Tilt",       0.0f, 1.0f, 0.5f, ParamScale::LINEAR, ""},
    {"Gain",       0.0f, 1.0f, 0.5f, ParamScale::LINEAR, ""}
};

// Elliptic Fourier Series Engine (3 harmonics)
// P1: Frequency
// P2: XY Balance
// P3: Harmonic 1 level
// P4: Harmonic 2 level
// P5: Harmonic 3 level
// P6: Phase warp (frequency skew)
// P7: Tilt (phase offset spread)
// P8: Gain (handled globally)
class EFSEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;

        xy_balance_ = xy_balance_target_ = 1.0f;
        h1_level_ = h1_level_target_ = 0.8f;
        h2_level_ = h2_level_target_ = 0.4f;
        h3_level_ = h3_level_target_ = 0.2f;
        phase_warp_ = phase_warp_target_ = 1.0f;
        tilt_ = tilt_target_ = 0.5f;

        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }

    const ParameterDef* GetParameterDefs() const override { return EFS_PARAMS; }
    uint8_t GetParameterCount() const override { return 7; }

    PhysicsPoint CalculatePoint(float phase) override {
        PhysicsPoint point;

        float warp = phase_warp_;
        if (warp < 0.1f) warp = 0.1f;
        float base = phase * warp;

        float tilt_angle = (tilt_ - 0.5f) * 2.0f * static_cast<float>(M_PI);

        float phase1 = base;
        float phase2 = base * 2.0f;
        float phase3 = base * 3.0f;

        float sum_levels = h1_level_ + h2_level_ + h3_level_;
        if (sum_levels < 0.001f) sum_levels = 0.001f;
        float inv_sum = 1.0f / sum_levels;

        float x = 0.0f;
        float y = 0.0f;

        x += h1_level_ * cosf(phase1);
        y += h1_level_ * sinf(phase1 + tilt_angle);

        x += h2_level_ * cosf(phase2 + 0.5f * tilt_angle);
        y += h2_level_ * sinf(phase2 - 0.25f * tilt_angle);

        x += h3_level_ * cosf(phase3 - tilt_angle);
        y += h3_level_ * sinf(phase3 + 0.75f * tilt_angle);

        x *= inv_sum;
        y *= inv_sum;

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
            case 2: h1_level_target_ = mapped_value; break;
            case 3: h2_level_target_ = mapped_value; break;
            case 4: h3_level_target_ = mapped_value; break;
            case 5: phase_warp_target_ = mapped_value; break;
            case 6: tilt_target_ = mapped_value; break;
            case 7: /* gain handled globally */ break;
        }
    }

protected:
    void SmoothParameters() override {
        DSPEngine::SmoothParameters();
        xy_balance_ += (xy_balance_target_ - xy_balance_) * PARAM_SMOOTH_COEFF;
        h1_level_ += (h1_level_target_ - h1_level_) * PARAM_SMOOTH_COEFF;
        h2_level_ += (h2_level_target_ - h2_level_) * PARAM_SMOOTH_COEFF;
        h3_level_ += (h3_level_target_ - h3_level_) * PARAM_SMOOTH_COEFF;
        phase_warp_ += (phase_warp_target_ - phase_warp_) * PARAM_SMOOTH_COEFF;
        tilt_ += (tilt_target_ - tilt_) * PARAM_SMOOTH_COEFF;
    }

private:
    volatile float xy_balance_ = 1.0f;
    volatile float h1_level_ = 0.8f;
    volatile float h2_level_ = 0.4f;
    volatile float h3_level_ = 0.2f;
    volatile float phase_warp_ = 1.0f;
    volatile float tilt_ = 0.5f;

    volatile float xy_balance_target_ = 1.0f;
    volatile float h1_level_target_ = 0.8f;
    volatile float h2_level_target_ = 0.4f;
    volatile float h3_level_target_ = 0.2f;
    volatile float phase_warp_target_ = 1.0f;
    volatile float tilt_target_ = 0.5f;
};

