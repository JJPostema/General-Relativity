#ifndef LIGHTRAY
#define LIGHTRAY

#include <array>

// -----------------------------
// Public type aliases
// -----------------------------
using State    = std::array<double, 6>;
using Position = std::array<double, 3>;
using Momenta  = std::array<double, 3>;

// geometry
double r_of_l(double l);
double dr_dl(double l);

// camera properties and light directions/momenta
Position cameraPosition(double l, double theta, double phi);
std::array<double, 2> lightDirection(const double theta_cs, const double phi_cs);
Momenta lightMomentum(Position pos,
                        double theta_cs,
                        double phi_cs);

// ode solver
inline void derivatives_inplace(const State &y, State &dy);
inline void rk4_step_inplace(State &y, std::array<State,4> &k, State &tmp, double dt);

// -----------------------------
// Example integrator routine
// -----------------------------
State ODEsolver(const Position& camPos, const Momenta& Mom);

#endif