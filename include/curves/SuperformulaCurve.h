#pragma once
#include "curves/ICurve.h"

class SuperformulaCurve : public ICurve {
public:
    PhysicsPoint CalculatePoint(const PhaseContext& context) override;
    RotatorConfig GetRotatorConfig() const override { return RotatorConfig::SUPERFORMULA; }
};
