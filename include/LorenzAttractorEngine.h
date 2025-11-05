#pragma once

#include "IterativeAttractorEngine.h"
#include "ParameterMap.h"

// Compile-time output scale factor for amplitude normalization
static constexpr float LORENZ_SCALE_FACTOR = 1.0f;

// Parameter definitions for Lorenz attractor (P2-P8)
static const ParameterDef LORENZ_PARAMS[6] = {
    {"Sigma",      5.0f, 30.0f, 10.0f, ParamScale::LINEAR, ""},
    {"Rho",       15.0f, 60.0f, 28.0f, ParamScale::LINEAR, ""},
    {"Beta",       1.0f,  4.0f,  2.6667f, ParamScale::LINEAR, ""},
    {"Warp",       0.1f, 10.0f,  1.0f, ParamScale::EXPONENTIAL_CENTERED, ""},  // Evolution speed multiplier
    {"Ref Mix",    0.0f,  0.6f,  0.2f, ParamScale::LINEAR, ""},
    {"Gain",       0.0f,  1.0f,  0.5f, ParamScale::LINEAR, ""}
};

class LorenzAttractorEngine : public IterativeAttractorEngine {
public:
    void Init(float sample_rate) override {
        IterativeAttractorEngine::Init(sample_rate);
        sigma_ = sigma_target_ = 10.0f;
        rho_ = rho_target_ = 28.0f;
        beta_ = beta_target_ = 2.6667f;
        SetIterationWarpTarget(1.0f);
        SetChaosMixTarget(1.0f);
        SetReferenceMixTarget(0.2f);
        SetVisualSlowdownFactor(VISUAL_SLOWDOWN_FACTOR);
    }

    const ParameterDef* GetParameterDefs() const override { return LORENZ_PARAMS; }
    uint8_t GetParameterCount() const override { return 6; }

    void SetParameter(uint8_t index, float value) override {
        switch (index) {
            case 1:
                sigma_target_ = value;
                break;
            case 2:
                rho_target_ = value;
                break;
            case 3:
                beta_target_ = value;
                break;
            case 4:
                SetIterationWarpTarget(value);
                break;
            case 5: {
                float ref = value;
                if (ref < 0.0f) ref = 0.0f;
                if (ref > 0.6f) ref = 0.6f;  // Match parameter definition
                SetReferenceMixTarget(ref);
                SetChaosMixTarget(1.0f - ref);  // Inverse relationship
                break;
            }
            case 6:
                // gain handled globally
                break;
        }
    }

protected:
    void SmoothAttractorParameters() override {
        sigma_ += (sigma_target_ - sigma_) * PARAM_SMOOTH_COEFF;
        rho_ += (rho_target_ - rho_) * PARAM_SMOOTH_COEFF;
        beta_ += (beta_target_ - beta_) * PARAM_SMOOTH_COEFF;

        if (sigma_ < 1.0f) sigma_ = 1.0f;
        if (rho_ < 0.0f) rho_ = 0.0f;
        if (beta_ < 0.1f) beta_ = 0.1f;
    }

    void StepAttractor(float dt, float& x, float& y, float& z) override {
        const float s = sigma_;
        const float r = rho_;
        const float b = beta_;

        float dx1, dy1, dz1;
        Derivatives(x, y, z, s, r, b, dx1, dy1, dz1);

        float x2 = x + 0.5f * dt * dx1;
        float y2 = y + 0.5f * dt * dy1;
        float z2 = z + 0.5f * dt * dz1;
        float dx2, dy2, dz2;
        Derivatives(x2, y2, z2, s, r, b, dx2, dy2, dz2);

        float x3 = x + 0.5f * dt * dx2;
        float y3 = y + 0.5f * dt * dy2;
        float z3 = z + 0.5f * dt * dz2;
        float dx3, dy3, dz3;
        Derivatives(x3, y3, z3, s, r, b, dx3, dy3, dz3);

        float x4 = x + dt * dx3;
        float y4 = y + dt * dy3;
        float z4 = z + dt * dz3;
        float dx4, dy4, dz4;
        Derivatives(x4, y4, z4, s, r, b, dx4, dy4, dz4);

        const float sixth = dt / 6.0f;
        x += sixth * (dx1 + 2.0f * dx2 + 2.0f * dx3 + dx4);
        y += sixth * (dy1 + 2.0f * dy2 + 2.0f * dy3 + dy4);
        z += sixth * (dz1 + 2.0f * dz2 + 2.0f * dz3 + dz4);
    }

    void OnResetState() override {}

    float GetAnalyticScaleFactor() const override {
#if ANALYTIC_NORMALIZATION_ENABLE
        return LORENZ_SCALE_FACTOR;
#else
        return 1.0f;
#endif
    }

private:
    static void Derivatives(float x, float y, float z,
                            float sigma, float rho, float beta,
                            float& dx, float& dy, float& dz) {
        dx = sigma * (y - x);
        dy = x * (rho - z) - y;
        dz = x * y - beta * z;
    }

    float sigma_ = 10.0f;
    float rho_ = 28.0f;
    float beta_ = 2.6667f;

    float sigma_target_ = 10.0f;
    float rho_target_ = 28.0f;
    float beta_target_ = 2.6667f;
};
