#ifndef COORD_SWITCH
#define COORD_SWITCH

#include <array>

using Pixel = std::array<double, 2>;

Pixel pixel_to_spherical(int x, int y, int WIDTH, int HEIGHT);
Pixel spherical_to_pixel(double theta, double phi, int WIDTH, int HEIGHT);

#endif