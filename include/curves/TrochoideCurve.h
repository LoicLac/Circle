#pragma once
#include "curves/ICurve.h"

class TrochoideCurve : public ICurve {
public:
    PhysicsPoint CalculatePoint(const PhaseContext& context) override;
    RotatorConfig GetRotatorConfig() const override { return RotatorConfig::STANDARD; }
};
