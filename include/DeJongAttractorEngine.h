#pragma once

#include "IterativeAttractorEngine.h"
#include "ParameterMap.h"

// Compile-time output scale factor for amplitude normalization
static constexpr float DEJONG_SCALE_FACTOR = 0.5f;

// Parameter definitions for De Jong attractor
// P1: Frequency (handled by base class)
// P2: A parameter
// P3: B parameter
// P4: C parameter
// P5: D parameter
// P6: Warp
// P7: Ref Mix
static const ParameterDef DEJONG_PARAMS[6] = {
    {"A",         -3.0f, 3.0f,  1.4f, ParamScale::LINEAR, ""},                // P2
    {"B",         -3.0f, 3.0f, -2.3f, ParamScale::LINEAR, ""},                // P3
    {"C",         -3.0f, 3.0f,  1.6f, ParamScale::LINEAR, ""},                // P4
    {"D",         -3.0f, 3.0f, -0.6f, ParamScale::LINEAR, ""},                // P5
    {"Warp",       0.1f, 10.0f, 1.0f, ParamScale::EXPONENTIAL_CENTERED, ""},  // Evolution speed multiplier
    {"Ref Mix",    0.0f, 0.6f,  0.2f, ParamScale::LINEAR, ""}                 // P7
};

class DeJongAttractorEngine : public IterativeAttractorEngine {
public:
    void Init(float sample_rate) override {
        IterativeAttractorEngine::Init(sample_rate);
        a_ = a_target_ = 1.4f;
        b_ = b_target_ = -2.3f;
        c_ = c_target_ = 1.6f;
        d_ = d_target_ = -0.6f;
        SetIterationWarpTarget(1.0f);
        SetChaosMixTarget(1.0f);
        SetReferenceMixTarget(0.2f);
        SetVisualSlowdownFactor(VISUAL_SLOWDOWN_FACTOR);
    }

    const ParameterDef* GetParameterDefs() const override { return DEJONG_PARAMS; }
    uint8_t GetParameterCount() const override { return 6; }

    void SetParameter(uint8_t index, float value) override {
        switch (index) {
            case 1:  // P2: A
                a_target_ = value;
                break;
            case 2:  // P3: B
                b_target_ = value;
                break;
            case 3:  // P4: C
                c_target_ = value;
                break;
            case 4:  // P5: D
                d_target_ = value;
                break;
            case 5:  // P6: Warp
                SetIterationWarpTarget(value);
                break;
            case 6: {  // P7: Ref Mix
                float ref = value;
                if (ref < 0.0f) ref = 0.0f;
                if (ref > 0.6f) ref = 0.6f;  // Match parameter definition
                SetReferenceMixTarget(ref);
                SetChaosMixTarget(1.0f - ref);  // Inverse relationship
                break;
            }
        }
    }

protected:
    void SmoothAttractorParameters() override {
        a_ += (a_target_ - a_) * PARAM_SMOOTH_COEFF;
        b_ += (b_target_ - b_) * PARAM_SMOOTH_COEFF;
        c_ += (c_target_ - c_) * PARAM_SMOOTH_COEFF;
        d_ += (d_target_ - d_) * PARAM_SMOOTH_COEFF;
    }

    void StepAttractor(float dt, float& x, float& y, float& z) override {
        // De Jong is a discrete map - perform exactly one iteration per call.
        // The dt parameter is ignored for discrete maps; frequency controls
        // how the output is sampled, not how the map evolves.
        (void)dt;  // Unused for discrete maps
        
        float x_new = sinf(a_ * y) - cosf(b_ * x);
        float y_new = sinf(c_ * x) - cosf(d_ * y);
        x = x_new;
        y = y_new;
        z = 0.0f;  // 2D attractor
    }

    void OnResetState() override {
        // Initial conditions are handled by base class Reset()
        // The base class sets x=0.1, y=0.0 which should work fine for De Jong
        // If needed, we could call RandomizeState() here to get varied starting points
    }

    float GetAnalyticScaleFactor() const override {
#if ANALYTIC_NORMALIZATION_ENABLE
        return DEJONG_SCALE_FACTOR;
#else
        return 1.0f;
#endif
    }

private:
    float a_ = 1.4f;
    float b_ = -2.3f;
    float c_ = 1.6f;
    float d_ = -0.6f;

    float a_target_ = 1.4f;
    float b_target_ = -2.3f;
    float c_target_ = 1.6f;
    float d_target_ = -0.6f;
};