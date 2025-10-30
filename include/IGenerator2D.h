#pragma once
#include "ParameterSnapshot.h"
#include "Point.h"
#include <cstddef> // For size_t

// Abstract interface for a 2D point generator.
// This is the main contract for all sound-producing engines.
class IGenerator2D {
public:
    virtual ~IGenerator2D() = default;

    // Called once before audio processing begins to set up the engine.
    virtual void Prepare(float sample_rate) = 0;

    // Called from the non-RT thread to update the target parameters.
    virtual void SetParameters(const ParameterSnapshot& snapshot) = 0;

    // Called from the non-RT thread to render a block of audio data.
    // Now accepts separate pointers for x and y to match the SoA layout.
    virtual void Process(float* x, float* y, size_t size) = 0;
};
