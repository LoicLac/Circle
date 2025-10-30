#include "curves/HarmonicXYCurve.h"
#include "PhaseEngine.h"
#include <cmath>

PhysicsPoint HarmonicXYCurve::CalculatePoint(const PhaseContext& context) {
    // Read smoothed parameters from the snapshot
    const float alpha = context.smoothed_params->p[1];
    const float xy_balance = fmaxf(context.smoothed_params->p[2], 1e-4f);
    const float beta = context.smoothed_params->p[3];
    const float a2_a1 = context.smoothed_params->p[4];
    const float b2_b1 = context.smoothed_params->p[5];
    const float phi_diff = context.smoothed_params->p[6];

    // Get the rotator states from the bank for 4 independent frequencies
    // r0: alpha * theta
    // r1: 2 * alpha * theta
    // r2: beta * theta
    // r3: 2 * beta * theta
    const float sin_a_theta = context.rotator_bank[0].Sin();
    const float sin_2a_theta = context.rotator_bank[1].Sin();
    const float cos_2a_theta = context.rotator_bank[1].Cos(); // Need cosine for angle addition
    const float sin_b_theta = context.rotator_bank[2].Sin();
    const float sin_2b_theta = context.rotator_bank[3].Sin();

    // Pre-calculate cos and sin of the phase offset once.
    const float cos_phi_diff = cosf(phi_diff);
    const float sin_phi_diff = sinf(phi_diff);

    // x(theta) = A1*sin(alpha*theta) + A2*sin(2*alpha*theta + phi_diff)
    // y(theta) = B1*sin(beta*theta)  + B2*sin(2*beta*theta)
    float amp_x1 = 1.0f;
    float amp_x2 = a2_a1;
    float amp_y1 = 1.0f;
    float amp_y2 = b2_b1;

    float norm_factor = 1.0f / (1.0f + fmaxf(amp_x2, amp_y2));

    // Correctly calculate sin(2*alpha*theta + phi_diff) using angle addition formula:
    // sin(A+B) = sin(A)cos(B) + cos(A)sin(B)
    float sin_2a_theta_plus_phi = sin_2a_theta * cos_phi_diff + cos_2a_theta * sin_phi_diff;

    PhysicsPoint point;
    point.x = (amp_x1 * sin_a_theta + amp_x2 * sin_2a_theta_plus_phi) * norm_factor;
    point.y = (amp_y1 * sin_b_theta + amp_y2 * sin_2b_theta) * norm_factor;

    // Apply XY Balance
    float x_scale = sqrtf(xy_balance);
    float y_scale = 1.0f / x_scale;
    point.x *= x_scale;
    point.y *= y_scale;

    return point;
}
