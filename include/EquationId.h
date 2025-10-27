#pragma once

// Global list of available equations/curves.
// Additional entries can be appended as new algorithms are implemented.
enum class EquationId {
    TROCHOIDE,
    ROSE_POLAR,
    SUPERFORMULA,
    HARMONIC_XY,
    CLIFFORD_ATTRACTOR,
    TINKERBELL_MAP
};

// High-level engine families used to render the equations.
enum class EngineFamily {
    NONE,
    PHASE,
    ITERATIVE,
    ODE,
    IMPLICIT
};
