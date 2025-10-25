#pragma once
#include <cmath>

enum class ParamScale {
    LINEAR,               // min + value * (max - min)
    LOG_FROM_MIN,         // min * pow(max/min, value)
    EXPONENTIAL_CENTERED  // pow(max, (value - 0.5) * 2)
};

struct ParameterDef {
    const char* name;
    float min_value;
    float max_value;
    float default_value;
    ParamScale scale;
    const char* unit;
};

// Standalone mapping function
inline float MapParameter(const ParameterDef& def, float normalized) {
    // Clamp input to [0, 1] for safety (handles noisy ADC or bugs)
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    
    switch(def.scale) {
        case ParamScale::LINEAR:
            return def.min_value + normalized * (def.max_value - def.min_value);
            
        case ParamScale::LOG_FROM_MIN:
            // min * pow(max/min, value)
            // Safety: handle min <= 0 (division by zero)
            if (def.min_value <= 0.0f) return def.min_value;
            return def.min_value * powf(def.max_value / def.min_value, normalized);
            
        case ParamScale::EXPONENTIAL_CENTERED:
            // Exponential scaling centered at geometric mean
            // Maps: 0.0 → min_value, 0.5 → sqrt(min*max), 1.0 → max_value
            // Example: min=0.25, max=4.0 → center=1.0, full range 0.25-4.0
            // More robust than pow(max, (val-0.5)*2) which only works for reciprocal pairs
            {
                float exponent = (normalized - 0.5f) * 2.0f;  // -1.0 to +1.0
                float center = sqrtf(def.min_value * def.max_value);  // Geometric mean
                float range_ratio = def.max_value / center;  // Upward scaling factor
                return center * powf(range_ratio, exponent);
            }
            
        default:
            return normalized;
    }
}

