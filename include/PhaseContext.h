#pragma once
#include "ParameterSnapshot.h"
#include <cstddef> // For size_t

// Forward-declare Rotator to avoid including the full header here.
class Rotator;

// A context object passed to an ICurve during block processing.
// It provides read-only access to the engine's state for the current block.
struct PhaseContext {
    const ParameterSnapshot* smoothed_params;
    Rotator* rotator_bank;
    size_t rotator_count;
};
