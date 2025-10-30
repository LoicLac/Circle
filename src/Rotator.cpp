#include "Rotator.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

constexpr int kRenormInterval = 4096;

void Rotator::Prepare(float sample_rate, float freq_hz) {
    const float phase_increment = 2.0f * M_PI * freq_hz / sample_rate;
    increment_cos_ = cosf(phase_increment);
    increment_sin_ = sinf(phase_increment);
}

void Rotator::Step() {
    const float old_cos = state_cos_;
    state_cos_ = old_cos * increment_cos_ - state_sin_ * increment_sin_;
    state_sin_ = old_cos * increment_sin_ + state_sin_ * increment_cos_;

    if (++steps_since_renorm_ >= kRenormInterval) {
        Renormalize();
    }
}

void Rotator::Reset() {
    state_cos_ = 1.0f;
    state_sin_ = 0.0f;
    steps_since_renorm_ = 0;
}

void Rotator::Renormalize() {
    const float mag = sqrtf(state_cos_ * state_cos_ + state_sin_ * state_sin_);
    if (mag > 1e-6) {
        state_cos_ /= mag;
        state_sin_ /= mag;
    }
    steps_since_renorm_ = 0;
}
