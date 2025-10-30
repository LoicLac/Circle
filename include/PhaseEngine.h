#pragma once
#include "IGenerator2D.h"
#include "Rotator.h"
#include "curves/ICurve.h"
#include <memory>

#define MAX_ROTATORS 4

class PhaseEngine : public IGenerator2D {
public:
    PhaseEngine() = default;
    ~PhaseEngine() = default;

    void Prepare(float sample_rate) override;
    void SetParameters(const ParameterSnapshot& snapshot) override;
    void Process(float* x, float* y, size_t size) override;

    void SetCurve(std::unique_ptr<ICurve> curve);
    
    Rotator& GetRotator(int index) { return audio_rotators_[index]; }
    PhysicsPoint ProcessVisualSample();

private:
    std::unique_ptr<ICurve> curve_;
    Rotator audio_rotators_[MAX_ROTATORS];
    Rotator visual_rotators_[MAX_ROTATORS];
    
    // The smoothed parameters are now owned by the Renderer.
    // The engine receives them in the SetParameters call.
    ParameterSnapshot smoothed_params_; 

    float sample_rate_;

    void ConfigureRotators(Rotator* bank, float frequency_divider);
    float MapBaseFrequency(float normalized) const;
};
