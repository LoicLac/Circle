#pragma once
#include <cmath>

class Rotator {
public:
    Rotator() = default;

    void Prepare(float sample_rate, float freq_hz);
    void Step();
    void Reset();
    void Renormalize();

    float Cos() const { return state_cos_; }
    float Sin() const { return state_sin_; }

private:
    float state_cos_ = 1.0f;
    float state_sin_ = 0.0f;
    float increment_cos_ = 1.0f;
    float increment_sin_ = 0.0f;
    int steps_since_renorm_ = 0;
};
