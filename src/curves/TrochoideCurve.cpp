#include "curves/TrochoideCurve.h"
#include "PhaseEngine.h" // To get access to rotators
#include <cmath>

PhysicsPoint TrochoideCurve::CalculatePoint(const PhaseContext& context) {
    // Read smoothed parameters from the snapshot
    const float k_ratio = context.smoothed_params->p[1];
    const float xy_balance = fmaxf(context.smoothed_params->p[2], 1e-4f);
    const float delta = context.smoothed_params->p[3];
    const float morph_s = context.smoothed_params->p[4];

    // Get the rotator states from the bank
    const float cos_theta = context.rotator_bank[0].Cos();
    const float sin_theta = context.rotator_bank[0].Sin();
    const float cos_k_theta = context.rotator_bank[1].Cos();
    const float sin_k_theta = context.rotator_bank[1].Sin();

    // Original Trochoide math, now using pre-calculated rotator values
    float R = 1.0f;
    float r = 1.0f / fmaxf(k_ratio, 0.5f);
    float d = delta * r;
    float s = morph_s;

    float R_plus_sr = R + s * r;

    PhysicsPoint point;
    point.x = R_plus_sr * cos_theta - d * cos_k_theta;
    point.y = R_plus_sr * sin_theta - d * sin_k_theta;

    // Apply XY Balance
    float x_scale = sqrtf(xy_balance);
    float y_scale = 1.0f / x_scale;
    point.x *= x_scale;
    point.y *= y_scale;

    return point;
}
