#pragma once
#include <cstdint>

class EncoderController {
public:
    void Init(uint8_t pin_a, uint8_t pin_b, uint8_t max_value = 7) {
        pin_a_ = pin_a;
        pin_b_ = pin_b;
        max_value_ = max_value;
        
        pinMode(pin_a_, INPUT_PULLUP);
        pinMode(pin_b_, INPUT_PULLUP);
        
        last_a_ = digitalRead(pin_a_);
        last_b_ = digitalRead(pin_b_);
        
        current_engine_ = 0;
    }
    
    void Process() {
        bool a = digitalRead(pin_a_);
        bool b = digitalRead(pin_b_);
        
        // Simple quadrature decoding
        if (a != last_a_) {
            if (a == b) {
                // Clockwise
                current_engine_++;
                if (current_engine_ >= max_value_) current_engine_ = 0;
                changed_ = true;
            } else {
                // Counter-clockwise
                if (current_engine_ == 0) current_engine_ = max_value_ - 1;
                else current_engine_--;
                changed_ = true;
            }
        }
        
        last_a_ = a;
        last_b_ = b;
    }
    
    uint8_t GetCurrentEngine() {
        return current_engine_;
    }
    
    bool HasChanged() {
        if (changed_) {
            changed_ = false;
            return true;
        }
        return false;
    }

private:
    uint8_t pin_a_;
    uint8_t pin_b_;
    bool last_a_;
    bool last_b_;
    uint8_t current_engine_ = 0;
    bool changed_ = false;
    uint8_t max_value_ = 7;  // NEW: configurable wrap limit
};

