#include "IterativeEngine.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr float kSmallSeed = 0.01f;

float Clamp01(float value) {
    return std::min(std::max(value, 0.0f), 1.0f);
}

float Lerp(float min_value, float max_value, float t) {
    return min_value + (max_value - min_value) * t;
}

int ComputeIterations(float normalized_speed) {
    int iterations = 1 + static_cast<int>(Clamp01(normalized_speed) * 4.0f);
    return std::max(iterations, 1);
}

void SoftClamp(float& x, float& y, float radius) {
    if (radius <= 0.0f) {
        return;
    }
    const float radius_sq = radius * radius;
    const float magnitude_sq = x * x + y * y;
    if (magnitude_sq > radius_sq && magnitude_sq > std::numeric_limits<float>::epsilon()) {
        const float scale = radius / std::sqrt(magnitude_sq);
        x *= scale;
        y *= scale;
    }
}

bool IsFinitePair(float x, float y) {
    return std::isfinite(x) && std::isfinite(y);
}

struct CliffordParams {
    int iterations = 1;
    float a = 1.7f;
    float b = 1.3f;
    float c = 0.7f;
    float d = 1.2f;
    float alpha = 0.97f;
    float scale = 1.0f;
    float energy_max = 6.0f;
};

struct TinkerbellParams {
    int iterations = 1;
    float a = 0.9f;
    float b = -0.6013f;
    float c = 2.0f;
    float d = 0.5f;
    float alpha = 0.95f;
    float scale = 1.0f;
    float energy_max = 6.0f;
};

CliffordParams MakeCliffordParams(const ParameterSnapshot& snapshot) {
    CliffordParams params;
    params.iterations = ComputeIterations(snapshot.p[0]);
    params.a = Lerp(-2.5f, 2.5f, Clamp01(snapshot.p[1]));
    params.b = Lerp(-2.5f, 2.5f, Clamp01(snapshot.p[2]));
    params.c = Lerp(-2.5f, 2.5f, Clamp01(snapshot.p[3]));
    params.d = Lerp(-2.5f, 2.5f, Clamp01(snapshot.p[4]));
    params.alpha = Lerp(0.90f, 0.999f, Clamp01(snapshot.p[5]));
    params.scale = Lerp(0.5f, 2.5f, Clamp01(snapshot.p[6]));
    params.energy_max = Lerp(2.0f, 12.0f, Clamp01(snapshot.p[7]));
    return params;
}

TinkerbellParams MakeTinkerbellParams(const ParameterSnapshot& snapshot) {
    TinkerbellParams params;
    params.iterations = ComputeIterations(snapshot.p[0]);
    params.a = Lerp(-1.2f, 1.2f, Clamp01(snapshot.p[1]));
    params.b = Lerp(-1.2f, 1.2f, Clamp01(snapshot.p[2]));
    params.c = Lerp(-2.0f, 2.0f, Clamp01(snapshot.p[3]));
    params.d = Lerp(-1.0f, 1.0f, Clamp01(snapshot.p[4]));
    params.alpha = Lerp(0.85f, 0.995f, Clamp01(snapshot.p[5]));
    params.scale = Lerp(0.5f, 2.0f, Clamp01(snapshot.p[6]));
    params.energy_max = Lerp(3.0f, 12.0f, Clamp01(snapshot.p[7]));
    return params;
}

void StepClifford(float& state_x, float& state_y, const CliffordParams& params) {
    for (int iteration = 0; iteration < params.iterations; ++iteration) {
        const float x = state_x;
        const float y = state_y;

        const float nx =
            static_cast<float>(std::sin(params.a * y)) +
            params.c * static_cast<float>(std::cos(params.a * x));
        const float ny =
            static_cast<float>(std::sin(params.b * x)) +
            params.d * static_cast<float>(std::cos(params.b * y));

        state_x = (1.0f - params.alpha) * x + params.alpha * nx;
        state_y = (1.0f - params.alpha) * y + params.alpha * ny;

        if (!IsFinitePair(state_x, state_y)) {
            state_x = kSmallSeed;
            state_y = 0.0f;
            break;
        }

        SoftClamp(state_x, state_y, params.energy_max);
    }
}

void StepTinkerbell(float& state_x, float& state_y, const TinkerbellParams& params) {
    for (int iteration = 0; iteration < params.iterations; ++iteration) {
        const float x = state_x;
        const float y = state_y;

        const float nx = (x * x - y * y) + params.a * x + params.b * y;
        const float ny = (2.0f * x * y) + params.c * x + params.d * y;

        state_x = (1.0f - params.alpha) * x + params.alpha * nx;
        state_y = (1.0f - params.alpha) * y + params.alpha * ny;

        if (!IsFinitePair(state_x, state_y)) {
            state_x = kSmallSeed;
            state_y = 0.0f;
            break;
        }

        SoftClamp(state_x, state_y, params.energy_max);
    }
}

} // namespace

void IterativeEngine::Prepare(float sample_rate) {
    sample_rate_ = sample_rate;
    ResetState();
}

void IterativeEngine::SetParameters(const ParameterSnapshot& snapshot) {
    smoothed_params_ = snapshot;
}

void IterativeEngine::Process(float* x, float* y, size_t size) {
    if (size == 0) {
        return;
    }

    switch (current_algorithm_) {
        case IterativeAlgorithm::TINKERBELL: {
            const TinkerbellParams params = MakeTinkerbellParams(smoothed_params_);
            for (size_t i = 0; i < size; ++i) {
                StepTinkerbell(audio_state_.x, audio_state_.y, params);
                x[i] = params.scale * audio_state_.x;
                y[i] = params.scale * audio_state_.y;
            }
            break;
        }
        case IterativeAlgorithm::CLIFFORD:
        default: {
            const CliffordParams params = MakeCliffordParams(smoothed_params_);
            for (size_t i = 0; i < size; ++i) {
                StepClifford(audio_state_.x, audio_state_.y, params);
                x[i] = params.scale * audio_state_.x;
                y[i] = params.scale * audio_state_.y;
            }
            break;
        }
    }
}

void IterativeEngine::SelectAlgorithm(IterativeAlgorithm algorithm) {
    current_algorithm_ = algorithm;
    ResetState();
}

PhysicsPoint IterativeEngine::ProcessVisualSample() {
    switch (current_algorithm_) {
        case IterativeAlgorithm::TINKERBELL: {
            TinkerbellParams params = MakeTinkerbellParams(smoothed_params_);
            params.iterations = std::max(1, params.iterations / 2);
            StepTinkerbell(visual_state_.x, visual_state_.y, params);
            return {params.scale * visual_state_.x, params.scale * visual_state_.y};
        }
        case IterativeAlgorithm::CLIFFORD:
        default: {
            CliffordParams params = MakeCliffordParams(smoothed_params_);
            params.iterations = std::max(1, params.iterations / 2);
            StepClifford(visual_state_.x, visual_state_.y, params);
            return {params.scale * visual_state_.x, params.scale * visual_state_.y};
        }
    }
}

void IterativeEngine::ResetState() {
    audio_state_.x = kSmallSeed;
    audio_state_.y = 0.0f;
    visual_state_.x = -kSmallSeed;
    visual_state_.y = 0.0f;
}
