#pragma once
#include <cstdint>
#include "Config.h"

// EMA filter for smooth analog inputs
class EMAFilter {
public:
    void Init(float alpha = INPUT_EMA_ALPHA) {
        alpha_ = alpha;
        value_ = 0.0f;
        initialized_ = false;
    }
    
    float Process(float input) {
        if (!initialized_) {
            value_ = input;
            initialized_ = true;
        } else {
            value_ = alpha_ * input + (1.0f - alpha_) * value_;
        }
        return value_;
    }
    
    float GetValue() const { return value_; }

private:
    float alpha_ = 0.05f;
    float value_ = 0.0f;
    bool initialized_ = false;
};

class InputController {
public:
    void Init() {
        // Initialize EMA filters for all analog inputs (from Config.h)
        for (int i = 0; i < ADC_CHANNELS; i++) {
            filters_[i].Init(INPUT_EMA_ALPHA);
        }
        
        // Read initial values
        for (int i = 0; i < ADC_CHANNELS; i++) {
            int raw = analogRead(A0 + i);
            float normalized = raw / ADC_RESOLUTION;  // From Config.h
            filters_[i].Process(normalized);
        }
    }
    
    void Process() {
        // Read and smooth all analog inputs
        for (int i = 0; i < ADC_CHANNELS; i++) {
            int raw = analogRead(A0 + i);
            float normalized = raw / ADC_RESOLUTION;  // From Config.h
            values_[i] = filters_[i].Process(normalized);
        }
    }
    
    float GetParameter(uint8_t index) const {
        if (index < ADC_CHANNELS) {
            return values_[index];
        }
        return 0.0f;
    }

private:
    EMAFilter filters_[ADC_CHANNELS];
    float values_[ADC_CHANNELS] = {0.0f};
};

