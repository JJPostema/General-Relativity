#ifndef RENDER_JPEG
#define RENDER_JPEG

#include <array>
#include <vector>

struct RGB {
    uint8_t r, g, b;
};

struct Image {
    int width;
    int height;
    std::vector<RGB> data;

    Image() : width(0), height(0) {}

    Image(int w, int h) : width(w), height(h), data(w*h) {}

    inline RGB& operator()(int x, int y) {
        return data[y * width + x];
    }

    inline const RGB& operator()(int x, int y) const {
        return data[y * width + x];
    }
};

Image loadSkybox(const std::string& filename, int W, int H);

void renderSkyBox(int width, int height, const std::vector<RGB>& data);

#endif

// struct RGBpixel {
//     unsigned int red;
//     unsigned int green;
//     unsigned int blue;

//     RGBpixel() : red(0), green(0), blue(0) {}
//     RGBpixel(unsigned int r, unsigned int g, unsigned int b)
//         : red(r), green(g), blue(b) {}
// };

// using Canvas = std::vector<std::vector<RGBpixel>>;

// void renderSkyBox(int width, int height, Canvas image);