#pragma once

#include "DSPEngine.h"
#include <cstdint>
#include <cmath>
#include <algorithm>

// Shared base for stateful iterative attractors (Lorenz, de Jong, Clifford…)
// Maps the FROT control to RK4 iteration counts, manages separate audio and
// visual integrators, and provides reference oscillator mixing plus XY balance.
class IterativeAttractorEngine : public DSPEngine {
public:
    void Init(float sample_rate) override {
        sample_rate_ = sample_rate;
        Reset();
        ConfigureNormalizers();
    }

    void Reset() override {
        DSPEngine::Reset();
        x_audio_ = 0.1f;
        y_audio_ = 0.0f;
        z_audio_ = 0.0f;
        x_visual_ = x_audio_;
        y_visual_ = y_audio_;
        z_visual_ = z_audio_;
        reference_phase_audio_ = 0.0f;
        reference_phase_visual_ = 0.0f;
        norm_tracker_audio_ = 1.0f;
        norm_tracker_visual_ = 1.0f;
        chaos_weight_normalized_ = 1.0f;
        ref_weight_normalized_ = 0.0f;
        xy_balance_sqrt_ = 1.0f;
        xy_balance_inv_sqrt_ = 1.0f;
        OnResetState();
    }

    void SetFrequency(float freq_hz) override {
        freq_hz_target_ = freq_hz;
        UpdatePhaseIncrements();
    }

    void RandomizeState(uint32_t seed) override {
        uint32_t s = seed ^ 0xA3C59AC3u;
        x_audio_ = 0.1f + 0.2f * RandomSigned(s);
        y_audio_ = 0.1f * RandomSigned(s);
        z_audio_ = 0.1f + 0.2f * RandomSigned(s);
        x_visual_ = x_audio_;
        y_visual_ = y_audio_;
        z_visual_ = z_audio_;
        reference_phase_audio_ = RandomSigned(s) * static_cast<float>(M_PI);
        reference_phase_visual_ = reference_phase_audio_;
        norm_tracker_audio_ = 1.0f;
        norm_tracker_visual_ = 1.0f;
        OnStateRandomized(s);
    }

protected:
    PhysicsPoint CalculatePoint(float /*phase*/) override {
        if (IsVisualCall()) {
            return ProcessVisual();
        }
        return ProcessAudioInternal();
    }

    void SmoothParameters() override {
        DSPEngine::SmoothParameters();

        iteration_warp_ += (iteration_warp_target_ - iteration_warp_) * PARAM_SMOOTH_COEFF;
        chaos_mix_ += (chaos_mix_target_ - chaos_mix_) * PARAM_SMOOTH_COEFF;
        ref_mix_ += (ref_mix_target_ - ref_mix_) * PARAM_SMOOTH_COEFF;

        if (iteration_warp_ < 0.05f) iteration_warp_ = 0.05f;
        chaos_mix_ = Constrain(chaos_mix_, 0.0f, 1.0f);
        ref_mix_ = Constrain(ref_mix_, 0.0f, 1.5f);

        // Precompute normalized mix weights to avoid runtime division
        const float mix_sum = chaos_mix_ + ref_mix_;
        if (mix_sum > 1.0f && mix_sum > 0.0f) {
            chaos_weight_normalized_ = chaos_mix_ / mix_sum;
            ref_weight_normalized_ = ref_mix_ / mix_sum;
        } else {
            chaos_weight_normalized_ = chaos_mix_;
            ref_weight_normalized_ = ref_mix_;
        }

        // Precompute sqrt and inverse sqrt for XY balance
        xy_balance_sqrt_ = 1.0f;
        xy_balance_inv_sqrt_ = 1.0f;

        SmoothAttractorParameters();
    }

    // Hooks for derived classes
    virtual void StepAttractor(float dt, float& x, float& y, float& z) = 0;
    virtual void SmoothAttractorParameters() = 0;
    virtual void OnResetState() {}
    virtual void OnStateRandomized(uint32_t /*seed*/) {}
    virtual float GetAnalyticScaleFactor() const { return 1.0f; }

    // Shared setters for child parameters
    void SetIterationWarpTarget(float warp) { iteration_warp_target_ = warp; }
    void SetChaosMixTarget(float mix) { chaos_mix_target_ = mix; }
    void SetReferenceMixTarget(float mix) { ref_mix_target_ = mix; }
    void SetVisualSlowdownFactor(float factor) {
        if (factor < 1.0f) factor = 1.0f;
        visual_slowdown_factor_ = factor;
    }

private:
    PhysicsPoint ProcessAudioInternal() {
        // Direct sonification: frequency controls evolution speed (warp)
        // Map frequency to warp: low freq = slow evolution, high freq = fast chaos
        const float freq = freq_hz_;
        const float freq_normalized = LogMapFrequency(freq);  // 0-1 range
        
        // Combine frequency-based warp with manual warp parameter
        const float base_warp = 1.0f + freq_normalized * 999.0f;  // 1-1000 range
        const float combined_warp = base_warp * iteration_warp_;
        
        // Evolution rate scales with warp
        // Higher warp = bigger time steps = faster/more chaotic evolution
        float dt = combined_warp * 0.00001f;  // Scale for audio rate
        dt = Constrain(dt, ITERATIVE_MIN_DT, ITERATIVE_MAX_DT);
        
        // Step the attractor EVERY audio sample
        // This makes the audio directly represent the attractor's movement
        StepAttractor(dt, x_audio_, y_audio_, z_audio_);
        
        // Safety clamping
        x_audio_ = Constrain(x_audio_, -ITERATIVE_MAX_COORD, ITERATIVE_MAX_COORD);
        y_audio_ = Constrain(y_audio_, -ITERATIVE_MAX_COORD, ITERATIVE_MAX_COORD);
        z_audio_ = Constrain(z_audio_, -ITERATIVE_MAX_COORD, ITERATIVE_MAX_COORD);
        
        // Reset if NaN/Inf
        if (!std::isfinite(x_audio_) || !std::isfinite(y_audio_) || !std::isfinite(z_audio_)) {
            x_audio_ = 0.1f; y_audio_ = 0.0f; z_audio_ = 0.0f;
        }
        
        // Direct output: attractor coordinates ARE the audio signal
        // No carrier, no modulation - pure attractor sonification
        return DirectSonification(x_audio_, y_audio_, z_audio_);
    }

    PhysicsPoint ProcessVisual() {
        // Visual now synced with audio - both use frequency-mapped warp
        const float freq = freq_hz_;
        const float freq_normalized = LogMapFrequency(freq);
        const float base_warp = 1.0f + freq_normalized * 999.0f;
        const float combined_warp = base_warp * iteration_warp_;
        
        const float visual_rate = (visual_update_rate_hz_ > 0.0f) ? visual_update_rate_hz_ : 1000.0f;
        
        // Visual evolution rate matches audio conceptually but at lower update rate
        float dt = combined_warp * 0.00001f * (sample_rate_ / visual_rate);
        dt = dt * (1.0f / visual_slowdown_factor_);
        dt = Constrain(dt, ITERATIVE_MIN_DT, ITERATIVE_MAX_DT);
        
        // Single RK4 step per visual update
        StepAttractor(dt, x_visual_, y_visual_, z_visual_);
        
        // Safety clamping
        x_visual_ = Constrain(x_visual_, -ITERATIVE_MAX_COORD, ITERATIVE_MAX_COORD);
        y_visual_ = Constrain(y_visual_, -ITERATIVE_MAX_COORD, ITERATIVE_MAX_COORD);
        z_visual_ = Constrain(z_visual_, -ITERATIVE_MAX_COORD, ITERATIVE_MAX_COORD);
        
        // Reset if NaN/Inf
        if (!std::isfinite(x_visual_) || !std::isfinite(y_visual_) || !std::isfinite(z_visual_)) {
            x_visual_ = 0.1f; y_visual_ = 0.0f; z_visual_ = 0.0f;
        }
        
        // Direct output matching audio approach
        return DirectSonification(x_visual_, y_visual_, z_visual_);
    }

    // Direct sonification: output attractor coordinates as audio
    PhysicsPoint DirectSonification(float x, float y, float z) {
        // Apply analytic scaling
        const float scale = GetAnalyticScaleFactor();
        
        // Mix chaos with reference if needed
        if (ref_weight_normalized_ > 0.0f && chaos_weight_normalized_ > 0.0f) {
            // Add subtle reference tone for orientation
            float ref_tone = sinf(reference_phase_audio_) * ref_weight_normalized_;
            x = x * chaos_weight_normalized_ + ref_tone;
            y = y * chaos_weight_normalized_ + ref_tone * 0.9f;  // Slight difference for stereo
        }
        
        PhysicsPoint point;
        
        // Apply adaptive normalization to prevent clipping
        const float radius_sq = x * x + y * y;
        const float radius = std::sqrt(radius_sq);
        
        // Fast envelope follower for dynamic range control
        const float alpha = (radius > norm_tracker_audio_ * 2.0f) ? 0.1f : 0.001f;
        norm_tracker_audio_ += alpha * (radius - norm_tracker_audio_);
        
        // Soft limiting with tanh
        const float target_level = 0.7f;
        if (norm_tracker_audio_ > 0.01f) {
            float gain = target_level / norm_tracker_audio_;
            gain = Constrain(gain, 0.1f, 10.0f);
            point.x = std::tanh(x * scale * gain);
            point.y = std::tanh(y * scale * gain);
        } else {
            point.x = x * scale;
            point.y = y * scale;
        }
        
        // Reference phase update (for optional reference tone)
        reference_phase_audio_ += two_pi_ * 100.0f / sample_rate_;  // 100Hz reference
        if (reference_phase_audio_ >= two_pi_) reference_phase_audio_ -= two_pi_;
        
        return point;
    }
    
    // Map frequency to normalized 0-1 range using logarithmic scaling
    float LogMapFrequency(float freq_hz) const {
        // Map 20Hz-20kHz to 0-1 logarithmically
        const float min_freq = 20.0f;
        const float max_freq = 20000.0f;
        
        // Manual clamp to avoid const issues
        float clamped = freq_hz;
        if (clamped < min_freq) clamped = min_freq;
        if (clamped > max_freq) clamped = max_freq;
        
        // Logarithmic mapping
        float log_min = std::log(min_freq);
        float log_max = std::log(max_freq);
        float log_freq = std::log(clamped);
        
        return (log_freq - log_min) / (log_max - log_min);
    }

    static float RandomSigned(uint32_t& state) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (static_cast<float>(state & 0x00FFFFFFu) / 0x00800000u) * 2.0f - 1.0f;
    }

    static constexpr float norm_track_alpha_ = 0.01f;
    static constexpr float norm_track_alpha_fast_ = 0.1f;
    static constexpr float two_pi_ = 2.0f * static_cast<float>(M_PI);

    // Shared state and parameters
    float x_audio_ = 0.1f;
    float y_audio_ = 0.0f;
    float z_audio_ = 0.0f;
    float x_visual_ = 0.1f;
    float y_visual_ = 0.0f;
    float z_visual_ = 0.0f;

    float reference_phase_audio_ = 0.0f;
    float reference_phase_visual_ = 0.0f;

    float norm_tracker_audio_ = 1.0f;
    float norm_tracker_visual_ = 1.0f;

    float iteration_warp_ = 1.0f;
    float iteration_warp_target_ = 1.0f;
    float chaos_mix_ = 1.0f;
    float chaos_mix_target_ = 1.0f;
    float ref_mix_ = 0.0f;
    float ref_mix_target_ = 0.0f;
    float visual_slowdown_factor_ = ITERATIVE_VISUAL_SLOWDOWN_FACTOR;

    // Precomputed values to avoid runtime calculations
    float chaos_weight_normalized_ = 1.0f;
    float ref_weight_normalized_ = 0.0f;
    float xy_balance_sqrt_ = 1.0f;
    float xy_balance_inv_sqrt_ = 1.0f;
    
};
