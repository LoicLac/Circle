#include "curves/RosePolarCurve.h"
#include "PhaseEngine.h"
#include <cmath>

PhysicsPoint RosePolarCurve::CalculatePoint(const PhaseContext& context) {
    // Read smoothed parameters from the snapshot
    const float k_petals = context.smoothed_params->p[1];
    const float xy_balance = fmaxf(context.smoothed_params->p[2], 1e-4f);
    const float gamma = context.smoothed_params->p[3];

    // Get the rotator states from the bank
    const float cos_theta = context.rotator_bank[0].Cos();
    const float sin_theta = context.rotator_bank[0].Sin();
    const float cos_k_theta = context.rotator_bank[1].Cos();

    // r(t) = R * sgn(cos(k*t)) * |cos(k*t)|^gamma
    float sgn = (cos_k_theta >= 0.0f) ? 1.0f : -1.0f;
    float r = sgn * powf(fabsf(cos_k_theta), gamma);

    PhysicsPoint point;
    point.x = r * cos_theta;
    point.y = r * sin_theta;

    // Apply XY Balance
    float x_scale = sqrtf(xy_balance);
    float y_scale = 1.0f / x_scale;
    point.x *= x_scale;
    point.y *= y_scale;

    return point;
}
