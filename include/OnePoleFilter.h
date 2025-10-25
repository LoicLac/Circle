#pragma once
#include <cmath>

// Simple one-pole lowpass/highpass filter for DC blocking and smoothing
class OnePoleFilter {
public:
    void Init(float sample_rate, float cutoff_freq, bool highpass = false) {
        sample_rate_ = sample_rate;
        SetCutoff(cutoff_freq);
        highpass_ = highpass;
        z1_ = 0.0f;
    }
    
    void SetCutoff(float cutoff_freq) {
        // Calculate coefficient from cutoff frequency
        float omega = 2.0f * M_PI * cutoff_freq / sample_rate_;
        float alpha = 1.0f - expf(-omega);
        coeff_ = alpha;
    }
    
    float Process(float input) {
        if (highpass_) {
            // Highpass: y[n] = (1-a) * (y[n-1] + x[n] - x[n-1])
            float output = (1.0f - coeff_) * (z1_ + input - prev_input_);
            z1_ = output;
            prev_input_ = input;
            return output;
        } else {
            // Lowpass: y[n] = a * x[n] + (1-a) * y[n-1]
            z1_ = coeff_ * input + (1.0f - coeff_) * z1_;
            return z1_;
        }
    }
    
    void Reset() {
        z1_ = 0.0f;
        prev_input_ = 0.0f;
    }

private:
    float sample_rate_ = 96000.0f;
    float coeff_ = 0.1f;
    float z1_ = 0.0f;
    float prev_input_ = 0.0f;
    bool highpass_ = false;
};

