#include "curves/SuperformulaCurve.h"
#include "PhaseEngine.h"
#include <cmath>

PhysicsPoint SuperformulaCurve::CalculatePoint(const PhaseContext& context) {
    // Read smoothed parameters from the snapshot
    const float m_petals = context.smoothed_params->p[1];
    const float xy_balance = fmaxf(context.smoothed_params->p[2], 1e-4f);
    const float n1 = context.smoothed_params->p[3];
    const float n2 = context.smoothed_params->p[4];
    const float n3 = context.smoothed_params->p[5];
    const float a = 1.0f; // Kept constant for now
    const float b = 1.0f; // Kept constant for now

    // Get the rotator states from the bank
    // Rotator 0: theta
    // Rotator 1: m*theta/4
    const float cos_theta = context.rotator_bank[0].Cos();
    const float sin_theta = context.rotator_bank[0].Sin();
    const float cos_m_theta_4 = context.rotator_bank[1].Cos();
    const float sin_m_theta_4 = context.rotator_bank[1].Sin();

    // r(theta) = (|cos(m*theta/4)/a|^n2 + |sin(m*theta/4)/b|^n3)^(-1/n1)
    float cos_term = fabsf(cos_m_theta_4 / a);
    float sin_term = fabsf(sin_m_theta_4 / b);

    // Add a small epsilon to prevent pow(0, negative) -> NaN
    float term1 = powf(cos_term + 1e-6f, n2);
    float term2 = powf(sin_term + 1e-6f, n3);
    
    float r = powf(term1 + term2, -1.0f / n1);
    
    // Safety clamp
    if (r > 5.0f) r = 5.0f;
    if (r < 0.01f) r = 0.01f;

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
