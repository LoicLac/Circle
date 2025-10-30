#pragma once
#include "curves/ICurve.h"

class HarmonicXYCurve : public ICurve {
public:
    PhysicsPoint CalculatePoint(const PhaseContext& context) override;
    RotatorConfig GetRotatorConfig() const override { return RotatorConfig::HARMONIC_XY; }
};
