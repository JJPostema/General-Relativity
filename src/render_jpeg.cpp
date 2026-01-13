#include <cstdio>
#include <iostream>
#include <vector>
#include <stdexcept>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"
#include "render_jpeg.h"

Image loadSkybox(const std::string& filename, int W, int H)
{
    int w, h, n;
    unsigned char* raw = stbi_load(filename.c_str(), &w, &h, &n, 3);

    Image img(W, H);

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            int p = 3 * (y * W + x); // 3 because jpeg has 3 channels
            img(x, y) = RGB{raw[p], raw[p + 1], raw[p + 2]};
        }
    }

    stbi_image_free(raw);
    return img;
}

void renderSkyBox(int width, int height, const std::vector<RGB>& data)
{
    std::vector<uint8_t> buffer(width * height * 3);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {

            const RGB& px = data[y * width + x];
            int idx = 3 * (y * width + x);

            buffer[idx]     = px.r;
            buffer[idx + 1] = px.g;
            buffer[idx + 2] = px.b;
        }
    }

    stbi_write_jpg("finalskybox.jpeg", width, height, 3, buffer.data(), 95);
}