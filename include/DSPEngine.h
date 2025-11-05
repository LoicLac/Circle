#pragma once
#include <cstdint>
#include <cmath>
#include "Config.h"
#include "ParameterMap.h"

// Default visual slowdown factor (can be overridden by build flag)
#ifndef VISUAL_SLOWDOWN_FACTOR
#define VISUAL_SLOWDOWN_FACTOR 10
#endif

// Parameter interpolation coefficient (for 96 kHz: 0.001 = ~1ms smoothing)
#ifndef PARAM_SMOOTH_COEFF
#define PARAM_SMOOTH_COEFF 0.001f
#endif

// Physics point structure (normalized coordinates -1.0 to 1.0)
struct PhysicsPoint {
    float x;
    float y;
};

// Base class for all DSP engines
class DSPEngine {
public:
    virtual ~DSPEngine() = default;
    
    // Initialize engine with sample rate
    virtual void Init(float sample_rate) = 0;
    
    // Get parameter definitions (engine-specific)
    virtual const ParameterDef* GetParameterDefs() const = 0;
    virtual uint8_t GetParameterCount() const = 0;
    
    // New method: accepts normalized input, maps via table, calls SetParameter
    void SetParameterNormalized(uint8_t index, float normalized_value) {
        // index is 1-7 for P2-P8, adjust to 0-6 for array
        if (index == 0) return;  // P1 handled via SetFrequency

        uint8_t array_index = static_cast<uint8_t>(index - 1);
        uint8_t parameter_count = GetParameterCount();
        if (array_index >= parameter_count) return;

        const ParameterDef* params = GetParameterDefs();
        if (!params) return;

        float mapped = MapParameter(params[array_index], normalized_value);
        SetParameter(index, mapped);
    }
    
    // Main entry points
    PhysicsPoint Process() { return ProcessAudio(); }  // Alias for compatibility
    
    PhysicsPoint ProcessAudio() {
        processing_visual_call_ = false;
        // Smooth parameters for zipper-free audio (called at audio rate)
        SmoothParameters();
        
        PhysicsPoint p = CalculatePoint(audio_phase_);
        p = audio_normalizer_.Process(p);
        AdvancePhase(audio_phase_, audio_phase_increment_);
        return p;
    }
    
    PhysicsPoint ProcessVisual() {
        processing_visual_call_ = true;
        // Visual uses target parameters directly (no smoothing needed at 1 kHz)
        PhysicsPoint p = CalculatePoint(visual_phase_);
        p = visual_normalizer_.Process(p);
        AdvancePhase(visual_phase_, visual_phase_increment_);
        return p;
    }
    
    // Set rotation frequency (P1 - common to all engines)
    virtual void SetFrequency(float freq_hz) = 0;
    
    // Set engine-specific parameter (index 1-7 for P2-P8)
    virtual void SetParameter(uint8_t index, float value) = 0;

    // Configure visual update cadence (defaults to 1 kHz)
    void SetVisualUpdateRate(float update_rate_hz) {
        if (update_rate_hz <= 0.0f) {
            return;
        }
        visual_update_rate_hz_ = update_rate_hz;
        UpdatePhaseIncrements();
        ConfigureNormalizers();
    }

    // Reset engine state
    virtual void Reset() {
        audio_phase_ = 0.0f;
        visual_phase_ = 0.0f;
        audio_normalizer_.Reset();
        visual_normalizer_.Reset();
    }

    // Optional: randomize internal state (iterative attractors override)
    virtual void RandomizeState(uint32_t /*seed*/) {}

protected:
    struct Normalizer {
        void Configure(float sample_rate,
                       float target,
                       float ratio_above,
                       float ratio_below,
                       float fast_ms,
                       float slow_ms,
                       float min_gain,
                       float max_gain) {
            sample_rate_ = sample_rate;
            target_amp_ = (target > 0.0f) ? target : 0.001f;
            ratio_above_ = (ratio_above > 0.0f) ? ratio_above : 0.0f;
            ratio_below_ = (ratio_below > 0.0f) ? ratio_below : 0.0f;
            min_gain_ = (min_gain >= 0.0f) ? min_gain : 0.0f;
            if (max_gain < min_gain_) {
                max_gain_ = min_gain_;
            } else {
                max_gain_ = max_gain;
            }
            fast_alpha_ = CalculateAlpha(sample_rate_, fast_ms);
            slow_alpha_ = CalculateAlpha(sample_rate_, slow_ms);
            Reset();
        }

        void SetBypassed(bool bypassed) { bypassed_ = bypassed; }

        void Reset() {
            fast_env_ = target_amp_ * target_amp_;
            slow_gain_ = 1.0f;
        }

        PhysicsPoint Process(const PhysicsPoint& in) {
            if (bypassed_ || sample_rate_ <= 0.0f) {
                return in;
            }

            const float power = in.x * in.x + in.y * in.y;
            fast_env_ += fast_alpha_ * (power - fast_env_);

            float fast_env_clamped = fast_env_;
            if (fast_env_clamped < 0.0f) {
                fast_env_clamped = 0.0f;
            }
            const float fast_amp = std::sqrt(fast_env_clamped);

            float desired_gain = slow_gain_;
            const float epsilon = 1e-6f;
            if (fast_amp <= epsilon) {
                desired_gain = max_gain_;
            } else if (fast_amp >= target_amp_) {
                const float ratio = (ratio_above_ > 0.0f) ? ratio_above_ : 0.0f;
                desired_gain = std::pow(target_amp_ / fast_amp, ratio);
            } else {
                const float ratio = (ratio_below_ > 0.0f) ? ratio_below_ : 0.0f;
                desired_gain = std::pow(target_amp_ / fast_amp, ratio);
            }

            if (desired_gain < min_gain_) desired_gain = min_gain_;
            if (desired_gain > max_gain_) desired_gain = max_gain_;

            slow_gain_ += slow_alpha_ * (desired_gain - slow_gain_);
            if (slow_gain_ < min_gain_) slow_gain_ = min_gain_;
            if (slow_gain_ > max_gain_) slow_gain_ = max_gain_;

            PhysicsPoint out = in;
            out.x *= slow_gain_;
            out.y *= slow_gain_;
            return out;
        }

    private:
        static float CalculateAlpha(float sample_rate, float time_ms) {
            if (sample_rate <= 0.0f || time_ms <= 0.0f) {
                return 1.0f;
            }
            const float tau = time_ms / 1000.0f;
            return 1.0f - std::exp(-1.0f / (sample_rate * tau));
        }

        float sample_rate_ = 0.0f;
        float target_amp_ = 0.7f;
        float ratio_above_ = 2.0f;
        float ratio_below_ = 1.0f;
        float min_gain_ = 0.1f;
        float max_gain_ = 4.0f;
        float fast_alpha_ = 1.0f;
        float slow_alpha_ = 1.0f;
        float fast_env_ = 0.0f;
        float slow_gain_ = 1.0f;
        bool bypassed_ = true;
    };

    void ConfigureNormalizers() {
        audio_normalizer_.Configure(sample_rate_,
                                    normalizer_target_,
                                    normalizer_ratio_above_,
                                    normalizer_ratio_below_,
                                    normalizer_fast_ms_,
                                    normalizer_slow_ms_,
                                    normalizer_min_gain_,
                                    normalizer_max_gain_);
        visual_normalizer_.Configure(visual_update_rate_hz_,
                                     normalizer_target_,
                                     normalizer_ratio_above_,
                                     normalizer_ratio_below_,
                                     normalizer_fast_ms_,
                                     normalizer_slow_ms_,
                                     normalizer_min_gain_,
                                     normalizer_max_gain_);
        const bool bypass = !normalizer_enabled_;
        audio_normalizer_.SetBypassed(bypass);
        visual_normalizer_.SetBypassed(bypass);
    }

    void SetNormalizerEnabled(bool enabled) {
        normalizer_enabled_ = enabled;
        ConfigureNormalizers();
    }

    void SetNormalizerTarget(float target_amp) {
        if (target_amp <= 0.0f) return;
        normalizer_target_ = target_amp;
        ConfigureNormalizers();
    }

    void SetNormalizerRatios(float ratio_above, float ratio_below) {
        if (ratio_above < 0.0f) ratio_above = 0.0f;
        if (ratio_below < 0.0f) ratio_below = 0.0f;
        normalizer_ratio_above_ = ratio_above;
        normalizer_ratio_below_ = ratio_below;
        ConfigureNormalizers();
    }

    void SetNormalizerTimes(float fast_ms, float slow_ms) {
        if (fast_ms > 0.0f) normalizer_fast_ms_ = fast_ms;
        if (slow_ms > 0.0f) normalizer_slow_ms_ = slow_ms;
        ConfigureNormalizers();
    }

    void SetNormalizerMinGain(float min_gain) {
        if (min_gain < 0.0f) min_gain = 0.0f;
        if (min_gain > 1.0f) min_gain = 1.0f;
        normalizer_min_gain_ = min_gain;
        if (normalizer_max_gain_ < normalizer_min_gain_) {
            normalizer_max_gain_ = normalizer_min_gain_;
        }
        ConfigureNormalizers();
    }

    void SetNormalizerMaxGain(float max_gain) {
        if (max_gain < 1.0f) max_gain = 1.0f;
        normalizer_max_gain_ = max_gain;
        if (normalizer_max_gain_ < normalizer_min_gain_) {
            normalizer_min_gain_ = normalizer_max_gain_;
        }
        ConfigureNormalizers();
    }

    // Sample rate (set at Init)
    float sample_rate_ = 48000.0f;
    
    // Thread-safe parameters (volatile for interrupt safety)
    // Main loop writes to _target, audio callback reads smoothed values
    volatile float freq_hz_ = 1.0f;
    volatile float freq_hz_target_ = 1.0f;

    // Dual independent phases
    volatile float audio_phase_ = 0.0f;           // Audio runs at full speed
    volatile float visual_phase_ = 0.0f;          // Visual runs at slowdown speed
    volatile float audio_phase_increment_ = 0.0f;
    volatile float visual_phase_increment_ = 0.0f;
    float visual_update_rate_hz_ = 1000.0f;
    Normalizer audio_normalizer_;
    Normalizer visual_normalizer_;
    bool normalizer_enabled_ = DSP_NORMALIZER_ENABLE_DEFAULT != 0;
    float normalizer_target_ = DSP_NORMALIZER_TARGET;
    float normalizer_ratio_above_ = DSP_NORMALIZER_RATIO_ABOVE;
    float normalizer_ratio_below_ = DSP_NORMALIZER_RATIO_BELOW;
    float normalizer_fast_ms_ = DSP_NORMALIZER_FAST_MS;
    float normalizer_slow_ms_ = DSP_NORMALIZER_SLOW_MS;
    float normalizer_min_gain_ = DSP_NORMALIZER_MIN_GAIN;
    float normalizer_max_gain_ = DSP_NORMALIZER_MAX_GAIN;

    bool IsVisualCall() const { return processing_visual_call_; }

    // Pure calculation method - takes phase as parameter
    virtual PhysicsPoint CalculatePoint(float phase) = 0;

    // Parameter smoothing - override in derived classes for engine-specific parameters
    // Default implementation smooths frequency only
    virtual void SmoothParameters() {
        // Interpolate frequency (zipper-free pitch changes)
        float target_freq = ClampFrequency(freq_hz_target_);
        freq_hz_target_ = target_freq;

        float smoothing_coeff = ComputeFrequencySmoothingCoeff();
        freq_hz_ += (target_freq - freq_hz_) * smoothing_coeff;
        freq_hz_ = ClampFrequency(freq_hz_);

        // Update phase increments based on smoothed frequency
        UpdatePhaseIncrements();
    }

    // Helper: update both phase increments (called by SetFrequency)
    void UpdatePhaseIncrements() {
        const float two_pi = 2.0f * static_cast<float>(M_PI);
        float clamped_freq = ClampFrequency(freq_hz_);
        freq_hz_ = clamped_freq;

        if (sample_rate_ > 0.0f) {
            audio_phase_increment_ = two_pi * clamped_freq / sample_rate_;
        } else {
            audio_phase_increment_ = 0.0f;
        }

        float clamped_target = ClampFrequency(freq_hz_target_);
        freq_hz_target_ = clamped_target;

        if (visual_update_rate_hz_ > 0.0f) {
            visual_phase_increment_ = two_pi * clamped_target / (visual_update_rate_hz_ * VISUAL_SLOWDOWN_FACTOR);
        } else {
            visual_phase_increment_ = 0.0f;
        }
    }

    // Helper: advance phase (takes volatile phase by reference for thread safety)
    void AdvancePhase(volatile float& phase, float phase_increment) {
        const float two_pi = 2.0f * static_cast<float>(M_PI);
        phase += phase_increment;

        float local_phase = phase;
        while (local_phase >= two_pi) {
            local_phase -= two_pi;
        }
        while (local_phase < 0.0f) {
            local_phase += two_pi;
        }
        phase = local_phase;
    }

    // Helper: constrain value
    float Constrain(float value, float min_val, float max_val) {
        if (value < min_val) return min_val;
        if (value > max_val) return max_val;
        return value;
    }

    float ClampFrequency(float freq_hz) const {
        if (freq_hz < 0.0f) {
            return 0.0f;
        }
        return freq_hz;
    }

    float ComputeFrequencySmoothingCoeff() const {
        constexpr float reference_rate = 96000.0f;
        const float reference_coeff = PARAM_SMOOTH_COEFF;

        if (sample_rate_ <= 0.0f) {
            return reference_coeff;
        }

        const float decay = 1.0f - reference_coeff;
        if (decay <= 0.0f) {
            return 1.0f;
        }

        const float tau = -1.0f / (reference_rate * std::log(decay));
        if (!std::isfinite(tau) || tau <= 0.0f) {
            return reference_coeff;
        }

        float coeff = 1.0f - std::exp(-1.0f / (sample_rate_ * tau));
        if (!std::isfinite(coeff)) {
            return reference_coeff;
        }

        if (coeff < 0.0f) return 0.0f;
        if (coeff > 1.0f) return 1.0f;
        return coeff;
    }

    bool processing_visual_call_ = false;
};
