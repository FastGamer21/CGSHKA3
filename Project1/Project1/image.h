#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "math.h"
#include "third_party/stb_image.h"
#include "third_party/stb_image_write.h"

struct Color {
    uint8_t r = 0, g = 0, b = 0;

    Color() = default;
    Color(uint8_t r, uint8_t g, uint8_t b) : r(r), g(g), b(b) {}

    // RGB БЫБЫБЫБЫЫЫ))))
    static Color fromVec3(const Vec3& c) {
        uint8_t cr = (uint8_t)(std::clamp(c.x, 0.0f, 1.0f) * 255.0f + 0.5f);
        uint8_t cg = (uint8_t)(std::clamp(c.y, 0.0f, 1.0f) * 255.0f + 0.5f);
        uint8_t cb = (uint8_t)(std::clamp(c.z, 0.0f, 1.0f) * 255.0f + 0.5f);
        return { cr, cg, cb };
    }

    Vec3 toVec3() const {
        return { r / 255.0f, g / 255.0f, b / 255.0f };
    }
};

class Image {
public:
    int width = 0;
    int height = 0;
    std::vector<uint8_t> pixels;

    Image() = default;

    Image(int w, int h, Color bg = { 0, 0, 0 }) : width(w), height(h), pixels(w * h * 3) {
        clear(bg);
    }

    void clear(Color bg) {
        for (int i = 0; i < width * height; ++i) {
            pixels[i * 3 + 0] = bg.r;
            pixels[i * 3 + 1] = bg.g;
            pixels[i * 3 + 2] = bg.b;
        }
    }

    void set(int x, int y, Color c) {
        if (x < 0 || y < 0 || x >= width || y >= height) return;
        int idx = (y * width + x) * 3;
        pixels[idx + 0] = c.r;
        pixels[idx + 1] = c.g;
        pixels[idx + 2] = c.b;
    }

    Color get(int x, int y) const {
        if (width <= 0 || height <= 0) return { 255, 255, 255 };
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        int idx = (y * width + x) * 3;
        return { pixels[idx + 0], pixels[idx + 1], pixels[idx + 2] };
    }

    // Берём цвет из текстуры
    Color sample(float u, float v) const {
        if (width <= 0 || height <= 0) return { 255, 255, 255 };
        u = u - std::floor(u);
        v = v - std::floor(v);
        int x = (int)(u * (width - 1));
        int y = (int)(v * (height - 1));
        return get(x, y);
    }

    bool load(const std::string& path) {
        stbi_set_flip_vertically_on_load(1);
        int w = 0, h = 0, ch = 0;
        uint8_t* data = stbi_load(path.c_str(), &w, &h, &ch, 3);
        if (!data) {
            std::cerr << "Failed to load texture: " << path << "\n";
            return false;
        }
        width = w;
        height = h;
        pixels.assign(data, data + w * h * 3);
        stbi_image_free(data);
        return true;
    }

    bool savePNG(const std::string& path) const {
        stbi_flip_vertically_on_write(1);
        return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
    }
};
