#pragma once

#include "IGenerator2D.h"
#include "EquationId.h"
#include "Point.h"

// Enumerates the iterative algorithms supported by the IterativeEngine.
enum class IterativeAlgorithm {
    CLIFFORD,
    TINKERBELL
};

class IterativeEngine : public IGenerator2D {
public:
    IterativeEngine() = default;
    ~IterativeEngine() override = default;

    void Prepare(float sample_rate) override;
    void SetParameters(const ParameterSnapshot& snapshot) override;
    void Process(float* x, float* y, size_t size) override;

    void SelectAlgorithm(IterativeAlgorithm algorithm);
    PhysicsPoint ProcessVisualSample();

private:
    struct IterativeState {
        float x = 0.0f;
        float y = 0.0f;
    };

    void ResetState();

    IterativeAlgorithm current_algorithm_ = IterativeAlgorithm::CLIFFORD;
    float sample_rate_ = 48000.0f;
    ParameterSnapshot smoothed_params_{};
    IterativeState audio_state_;
    IterativeState visual_state_;
};
