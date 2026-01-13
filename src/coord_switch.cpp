#include "coord_switch.h"
#include <cmath>
#include <array>
#include <iostream>

const double PI = 3.14159265358979323846;

using Pixel = std::array<double, 2>;

Pixel pixel_to_spherical(int x, int y, int WIDTH, int HEIGHT) {
    double u = x / static_cast<double>(WIDTH);
    double v = y / static_cast<double>(HEIGHT);

    // equirectangular conversion:
    // phi   in [0, 2π]
    // theta in [0, π]
    double phi   = 2.0 * PI * u;
    double theta = PI * v;

    return {theta, phi};
}

Pixel spherical_to_pixel(double theta, double phi, int WIDTH, int HEIGHT) {
    if (phi > 2 * PI) phi -= 2.0 * PI;
    if (phi < 0) phi += 2.0 * PI;

    // convert spherical → normalised UV coordinates
    double u = phi / (2.0 * PI);   // [0,1]
    double v = theta / PI;          // [0,1]

    // convert to Image coordinates
    double px = u * WIDTH;
    double py = v * HEIGHT;

    return {px, py};
}
