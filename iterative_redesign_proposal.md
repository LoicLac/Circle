# Iterative Engine Redesign Proposal

## Current Problems
1. Frequency controls attractor evolution speed (wrong conceptually)
2. Output is raw chaotic x,y coordinates (no pitch control)
3. De Jong discrete map doesn't fit continuous framework
4. No clear sonification strategy

## Proposed Solution: Orbit Scanning

### Core Concept
- Attractor evolves at FIXED rate (independent of frequency)
- Frequency controls how we "read" the attractor's trajectory
- Output has clear pitch at the requested frequency

### Implementation

```cpp
class IterativeAttractorEngine : public DSPEngine {
private:
    // Attractor state evolves at fixed rate
    static constexpr float ATTRACTOR_UPDATE_RATE = 1000.0f; // 1kHz evolution
    float attractor_accumulator_ = 0.0f;
    
    // Circular buffer to store attractor trajectory
    static constexpr size_t ORBIT_BUFFER_SIZE = 1024;
    float orbit_x_[ORBIT_BUFFER_SIZE];
    float orbit_y_[ORBIT_BUFFER_SIZE];
    size_t orbit_write_pos_ = 0;
    
    // Phase for reading the orbit at audio rate
    float read_phase_ = 0.0f;
    
    PhysicsPoint ProcessAudioInternal() {
        // Step 1: Update attractor at fixed rate (independent of freq)
        attractor_accumulator_ += ATTRACTOR_UPDATE_RATE / sample_rate_;
        while (attractor_accumulator_ >= 1.0f) {
            attractor_accumulator_ -= 1.0f;
            
            // Fixed evolution step
            const float dt = 0.01f; // Fixed time step
            StepAttractor(dt, x_audio_, y_audio_, z_audio_);
            
            // Store in circular buffer
            orbit_x_[orbit_write_pos_] = x_audio_;
            orbit_y_[orbit_write_pos_] = y_audio_;
            orbit_write_pos_ = (orbit_write_pos_ + 1) % ORBIT_BUFFER_SIZE;
        }
        
        // Step 2: Read orbit at frequency-controlled rate
        float phase_increment = freq_hz_ / sample_rate_;
        read_phase_ += phase_increment;
        if (read_phase_ >= 1.0f) read_phase_ -= 1.0f;
        
        // Interpolate orbit position
        float pos = read_phase_ * ORBIT_BUFFER_SIZE;
        size_t idx0 = (size_t)pos;
        size_t idx1 = (idx0 + 1) % ORBIT_BUFFER_SIZE;
        float frac = pos - idx0;
        
        float x = orbit_x_[idx0] * (1-frac) + orbit_x_[idx1] * frac;
        float y = orbit_y_[idx0] * (1-frac) + orbit_y_[idx1] * frac;
        
        // Step 3: Use attractor shape to modulate carrier
        float carrier = sinf(2 * M_PI * read_phase_);
        float modulation = 1.0f + 0.5f * (x + y);  // Shape influence
        
        PhysicsPoint out;
        out.x = carrier * modulation;
        out.y = carrier * modulation * 0.9f;  // Slight stereo
        
        return out;
    }
};
```

## Alternative Approaches

### Option B: Phase Distortion Synthesis
```cpp
// Use attractor to distort sine phase
float phase = 2 * M_PI * (audio_phase_ + 0.3f * x_audio_);
out.x = sinf(phase);
```

### Option C: FM Synthesis
```cpp
// Attractor as FM modulator
float modulation_index = 2.0f + x_audio_;
float carrier_phase = 2 * M_PI * audio_phase_;
float modulator_phase = carrier_phase * ratio_ + y_audio_;
out.x = sinf(carrier_phase + modulation_index * sinf(modulator_phase));
```

### Option D: Wavetable Scanning
```cpp
// Attractor coordinates scan 2D wavetable
float table_x = (x_audio_ + 1.0f) * 0.5f;  // Normalize to 0-1
float table_y = (y_audio_ + 1.0f) * 0.5f;
out.x = wavetable_2d_[table_x][table_y] * sinf(2 * M_PI * audio_phase_);
```

## Benefits of Redesign

1. **Clear frequency control**: Output has pitch at requested frequency
2. **Stable attractor**: Evolution independent of audio rate
3. **Musical output**: Tonal rather than noise
4. **Visual consistency**: Attractor shape visible regardless of frequency
5. **Better parameter mapping**: Warp controls modulation depth, not chaos

## Implementation Priority

1. Start with Orbit Scanning (most intuitive)
2. Add Phase Distortion as alternative mode
3. Consider FM/Wavetable for future expansion
