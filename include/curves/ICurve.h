#pragma once
#include "Point.h"
#include "PhaseContext.h"

enum class RotatorConfig {
    STANDARD,      // r0 = freq, r1 = freq * p1
    SUPERFORMULA,  // r0 = freq, r1 = freq * p1 / 4
    HARMONIC_XY    // r0 = freq*p1, r1 = freq*p1*2, r2 = freq*p3, r3 = freq*p3*2
};

// Abstract interface for a stateless, phase-driven formula.
// An ICurve relies on a PhaseEngine to manage its state (phase, etc.)
// and provides the pure mathematical function to generate a point.
class ICurve {
public:
    virtual ~ICurve() = default;

    // Calculates a single point based on the context provided by the host engine.
    virtual PhysicsPoint CalculatePoint(const PhaseContext& context) = 0;

    // Allows the curve to declare its rotator requirements.
    virtual RotatorConfig GetRotatorConfig() const = 0;
};
