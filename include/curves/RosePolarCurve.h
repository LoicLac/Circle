#pragma once
#include "curves/ICurve.h"

class RosePolarCurve : public ICurve {
public:
    PhysicsPoint CalculatePoint(const PhaseContext& context) override;
    RotatorConfig GetRotatorConfig() const override { return RotatorConfig::STANDARD; }
};
