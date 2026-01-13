#include <cmath>
#include <iostream>
#include <array>
#include <limits>

// state vector encapsulating all info
// about coords and their momenta
using State     = std::array<double, 6>;
using Position  = std::array<double, 3>;
using Momenta   = std::array<double, 3>;

// Ellis wormhole params
// hole mouth has width `rho`
static constexpr double rho = 10.0;

static inline double r_of_l(double l) noexcept {
    return std::sqrt(l * l + rho * rho);
}
static inline double dr_dl(double l) noexcept {
    double denom = std::sqrt(l * l + rho * rho);
    // denom won't be zero except exactly at l=0; handle robustly
    return (denom == 0.0) ? 0.0 : (l / denom);
}

// camera light-ray properties
Position cameraPosition(const double l, const double theta, const double phi){
    return Position{l, theta, phi};
}

std::array<double, 2> lightDirection(const double theta_cs, const double phi_cs){
    return std::array<double, 2>{ theta_cs, phi_cs };
}

Momenta lightMomentum(const Position pos, const double theta_cs, const double phi_cs){
    const double l = pos[0];
    const double theta = pos[1];
    const double r = r_of_l(l);

    // Using local temporaries to help optimiser and readability
    const double stheta_cs = std::sin(theta_cs);
    const double ctheta_cs = std::cos(theta_cs);
    const double cphi_cs = std::cos(phi_cs);
    const double sphi_cs = std::sin(phi_cs);
    const double stheta = std::sin(theta);

    // momenta from your original formula
    const double p_l     = -stheta_cs * cphi_cs;
    const double p_theta = r * ctheta_cs;
    const double p_phi   = -r * stheta * stheta_cs * sphi_cs;

    return Momenta{p_l, p_theta, p_phi};
}

static inline void derivatives_inplace(const State &y, State &dy) noexcept {
    // unpack
    const double l    = y[0];
    const double theta = y[1];
    const double phi = y[2]; // phi only needed for nothing except sin(theta) etc
    const double p_l  = y[3];
    const double p_t  = y[4];
    const double p_p  = y[5];

    // cache trig & metric values
    const double sinth = std::sin(theta);
    // protect against sinth ~ 0
    const double EPS = 1e-14;
    const double s = (std::fabs(sinth) < EPS) ? (sinth >= 0.0 ? EPS : -EPS) : sinth;
    const double s2 = s * s;
    const double s3 = s2 * s;

    const double r = r_of_l(l);
    const double drdl = dr_dl(l);
    const double r2 = r * r;
    const double r3 = r2 * r;

    // combine squared momentum terms once
    const double B2 = p_t * p_t + (p_p * p_p) / s2;

    // RHS (from your original equations)
    dy[0] = p_l;
    dy[1] = p_t / r2;
    dy[2] = p_p / (r2 * s2);
    dy[3] = B2 * drdl / r3;
    dy[4] = (p_p * p_p) * std::cos(theta) / (r2 * s3);
    dy[5] = 0.0; // conserved
}

static inline void rk4_single_step(const State &y, State &yout, std::array<State,4> &k, State &tmp, double dt) noexcept {
    derivatives_inplace(y, k[0]);

    for (int i = 0; i < 6; ++i) tmp[i] = y[i] + 0.5 * dt * k[0][i];
    derivatives_inplace(tmp, k[1]);

    for (int i = 0; i < 6; ++i) tmp[i] = y[i] + 0.5 * dt * k[1][i];
    derivatives_inplace(tmp, k[2]);

    for (int i = 0; i < 6; ++i) tmp[i] = y[i] + dt * k[2][i];
    derivatives_inplace(tmp, k[3]);

    for (int i = 0; i < 6; ++i)
        yout[i] = y[i] + (dt / 6.0) * (k[0][i] + 2.0 * k[1][i] + 2.0 * k[2][i] + k[3][i]);
}

static inline double max_abs_diff(const State &a, const State &b) noexcept {
    double m = 0.0;
    for (int i = 0; i < 6; ++i) {
        double d = std::fabs(a[i] - b[i]);
        if (d > m) m = d;
    }
    return m;
}

// adaptive RK4 solver
State ODEsolver(const Position& camPos, const Momenta& Mom) {
    // initial state
    State y = { camPos[0], camPos[1], camPos[2], Mom[0], Mom[1], Mom[2] };

    // adaptive parameters (tunable)
    double dt = 0.5;               // initial timestep (coarse)
    const double dt_min = 1e-4;    // don't go below this
    const double dt_max = 2.0;     // don't grow beyond this
    const double tol = 1e-6;       // target local error (max-abs)
    const double safety = 0.95;    // safety factor on dt update
    const int max_retries = 20;    // avoid infinite loop on one step

    const long max_steps = 1e6; // keep an upper bound; tuned down from 1e6
    std::array<State,4> k;
    State tmp, y_full, y_half1, y_half2;

    long steps = 0;
    while (std::abs(y[0]) <= 100.0 && steps < max_steps) {
        // ensure dt doesn't send us too far: optional safety: if crossing boundary soon, shrink
        if (dt > dt_max) dt = dt_max;
        if (dt < dt_min) dt = dt_min;

        // attempt step with adaptivity
        int tries = 0;
        bool accept = false;
        while (!accept && tries < max_retries) {
            // one full step
            rk4_single_step(y, y_full, k, tmp, dt);

            // two half steps
            rk4_single_step(y, y_half1, k, tmp, dt * 0.5);
            rk4_single_step(y_half1, y_half2, k, tmp, dt * 0.5);

            // error estimate: difference between full step and two half steps
            double err = max_abs_diff(y_full, y_half2);

            if (err <= tol) {
                // accept the more accurate half-step result
                y = y_half2;
                accept = true;

                // adjust dt up (avoid division by zero)
                if (err > 0.0) {
                    // scale ~ (tol/err)^(1/5) for RK4 (order 4 -> exponent 1/(p+1) for Richardson)
                    double factor = safety * std::pow(tol / err, 0.2);
                    // bound growth
                    factor = std::min(factor, 5.0);
                    dt *= factor;
                    if (dt > dt_max) dt = dt_max;
                } else {
                    // if error is zero (unlikely), boost dt a bit
                    dt = std::min(dt * 2.0, dt_max);
                }
            } else {
                // reject: shrink dt and retry
                double factor = safety * std::pow(tol / (err + 1e-30), 0.2);
                // bound shrink factor (avoid stalling)
                factor = std::max(factor, 0.1);
                dt *= factor;
                if (dt < dt_min) dt = dt_min;
                ++tries;
            }
        } // attempts

        // if we repeatedly failed to step (exceeded tries), fall back to taking the full-step to avoid deadlock
        if (!accept) {
            y = y_full;
            // reduce dt to be safer next time
            dt = std::max(dt * 0.25, dt_min);
        }

        ++steps;
    }
    return y;
}
