#include "PhaseEngine.h"
#include "Config.h" // For VISUAL_SLOWDOWN_FACTOR
#include <algorithm>
#include <cmath>

void PhaseEngine::Prepare(float sample_rate) {
    sample_rate_ = sample_rate;
    for (auto& r : audio_rotators_) {
        r.Reset();
    }
    for (auto& r : visual_rotators_) {
        r.Reset();
    }
    // Initialize parameters to a default state
    for(int i=0; i<16; ++i) {
        smoothed_params_.p[i] = 0.f;
    }
}

void PhaseEngine::SetParameters(const ParameterSnapshot& snapshot) {
    // This is called from the non-RT thread (Renderer) with already smoothed params.
    smoothed_params_ = snapshot;
}

void PhaseEngine::SetCurve(std::unique_ptr<ICurve> curve) {
    curve_ = std::move(curve);
    for (auto& r : audio_rotators_) {
        r.Reset();
    }
    for (auto& r : visual_rotators_) {
        r.Reset();
    }
}

void PhaseEngine::Process(float* x, float* y, size_t size) {
    // 1. Parameter smoothing is now done by the Renderer.
    // 2. Configure rotators for the audio path.
    if (curve_) {
        ConfigureRotators(audio_rotators_, 1.0f);
    }

    // 3. Prepare the context for the curve
    PhaseContext context;
    context.smoothed_params = &smoothed_params_;
    context.rotator_bank = audio_rotators_;
    context.rotator_count = MAX_ROTATORS;

    // 4. Loop and generate samples.
    if (!curve_) {
        // If no curve is set, output silence.
        for (size_t i = 0; i < size; ++i) {
            x[i] = 0.0f;
            y[i] = 0.0f;
        }
        return;
    }

    for (size_t i = 0; i < size; ++i) {
        PhysicsPoint p = curve_->CalculatePoint(context);
        x[i] = p.x;
        y[i] = p.y;
        for(auto& r : audio_rotators_) {
            r.Step();
        }
    }
}

PhysicsPoint PhaseEngine::ProcessVisualSample() {
    // Step the visual rotators
    if (curve_) {
        ConfigureRotators(visual_rotators_, static_cast<float>(VISUAL_SLOWDOWN_FACTOR));
    }

    for(auto& r : visual_rotators_) {
        r.Step();
    }

    // Prepare context using visual rotators
    PhaseContext context;
    context.smoothed_params = &smoothed_params_;
    context.rotator_bank = visual_rotators_;
    context.rotator_count = MAX_ROTATORS;

    // Calculate and return point
    if (curve_) {
        return curve_->CalculatePoint(context);
    }
    return {0.f, 0.f};
}

void PhaseEngine::ConfigureRotators(Rotator* bank, float frequency_divider) {
    if (!curve_) {
        return;
    }

    const float divider = std::max(frequency_divider, 1.0f);
    const float base_freq_hz = std::max(MapBaseFrequency(smoothed_params_.p[0]) / divider, 0.1f);
    const float ratio_p1 = std::min(std::max(smoothed_params_.p[1], 0.05f), 16.0f);
    const float ratio_p3 = std::min(std::max(smoothed_params_.p[3], 0.05f), 16.0f);

    for (int i = 0; i < MAX_ROTATORS; ++i) {
        bank[i].Prepare(sample_rate_, 0.0f);
    }

    switch (curve_->GetRotatorConfig()) {
        case RotatorConfig::STANDARD:
            bank[0].Prepare(sample_rate_, base_freq_hz);
            bank[1].Prepare(sample_rate_, base_freq_hz * ratio_p1);
            break;
        case RotatorConfig::SUPERFORMULA:
            bank[0].Prepare(sample_rate_, base_freq_hz);
            bank[1].Prepare(sample_rate_, base_freq_hz * ratio_p1 * 0.25f);
            break;
        case RotatorConfig::HARMONIC_XY:
            bank[0].Prepare(sample_rate_, base_freq_hz * ratio_p1);
            bank[1].Prepare(sample_rate_, base_freq_hz * ratio_p1 * 2.0f);
            bank[2].Prepare(sample_rate_, base_freq_hz * ratio_p3);
            bank[3].Prepare(sample_rate_, base_freq_hz * ratio_p3 * 2.0f);
            break;
    }
}

float PhaseEngine::MapBaseFrequency(float normalized) const {
    float clamped = std::min(std::max(normalized, 0.0f), 1.0f);
    const float min_octave = static_cast<float>(FROT_MIN_OCTAVE);
    const float max_octave = static_cast<float>(FROT_MAX_OCTAVE);
    float octave = min_octave + clamped * (max_octave - min_octave);
    return BASE_FREQ_C1 * powf(2.0f, octave - 1.0f);
}
