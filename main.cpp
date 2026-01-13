#include <iostream>
#include <vector>
#include <stdexcept>

// include libs for reading image pixel values
// and writing RBG values to .jpeg
#define STB_IMAGE_IMPLEMENTATION
#include "src/stb_image.h"
#include "src/stb_image_write.h"

// source file functions
#include "src/render_jpeg.h"
#include "src/lightray.h"
#include "src/coord_switch.h"

// (physical) constants
const int JUPITER_WIDTH  = 1750;
const int JUPITER_HEIGHT = 875;
const int GARGANTUA_WIDTH  = 2048;
const int GARGANTUA_HEIGHT = 1024;

const double PI = 3.14159265358979323;

// no separate util folder for single function
inline int positive_mod(int v, int m) {
    v %= m;
    return v < 0 ? v + m : v;
}

int main() {
    std::cout << "Loading skyboxes..." << "\n";

    Image skybox_jupiter =
        loadSkybox("skybox_gargantua.jpeg", JUPITER_WIDTH, JUPITER_HEIGHT);

    Image skybox_gargantua =
        loadSkybox("skybox_jupiter.jpeg", GARGANTUA_WIDTH, GARGANTUA_HEIGHT);

    // Camera position
    Position camPos = cameraPosition(-10.0, PI/2, 0.0); // wormhole @ origin (middle of Image)

    // Final resolution
    int finalWidth  = 1000;
    int finalHeight = 500;

    Image finalImage(finalWidth, finalHeight);

    std::cout << "Rendering new skybox...\n";

    for (int x = 0; x < finalWidth; ++x) {
        if (x % 50 == 0) {
            std::cout << x << " / " << finalWidth << "\n";
        }
        for (int y = 0; y < finalHeight; ++y) {
            // compute direction
            Pixel cs = pixel_to_spherical(x, y, finalWidth, finalHeight);
            
            // momenta
            Momenta Mom = lightMomentum(camPos, cs[0], cs[1]);

            // trivial ODE solver
            State endState = ODEsolver(camPos, Mom);

            // choose skybox based on sign of radial coordinate
            bool useJupiter = (endState[0] < 0);
            const Image& sky = useJupiter ? skybox_jupiter : skybox_gargantua;

            int W = sky.width;
            int H = sky.height;

            // map spherical -> pixel
            Pixel coord = spherical_to_pixel(endState[1], endState[2], W, H);

            int sx = positive_mod((int)coord[0], W);
            int sy = positive_mod((int)coord[1], H);

            finalImage(x, y) = sky(sx, sy);
        }
    }

    renderSkyBox(finalWidth, finalHeight, finalImage.data);

    std::cout << "Finished rendering!" << "\n";
    return 0;
}
