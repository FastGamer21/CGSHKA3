#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "camera.h"
#include "image.h"
#include "math.h"
#include "model.h"
#include "rasterizer.h"
#include "shader.h"
#include "window.h"

std::string findModelPath(int argc, char** argv) {
    if (argc > 1) return argv[1];

    const std::vector<std::string> candidates = {
        "FastGamer/FG.obj",
        "../FastGamer/FG.obj",
        "../../FastGamer/FG.obj"
    };
    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return "FastGamer/FG.obj";
}

// Чё-то такой грустный Zетник? Z буфер
void buildZBufferImage(const std::vector<float>& zbuffer, int width, int height, Image& outImg) {
    float minZ = std::numeric_limits<float>::infinity();
    float maxZ = -std::numeric_limits<float>::infinity();

    for (float z : zbuffer) {
        if (std::isfinite(z)) {
            minZ = std::min(minZ, z);
            maxZ = std::max(maxZ, z);
        }
    }

    outImg.clear({ 0, 0, 0 });
    float range = std::max(maxZ - minZ, 1e-6f);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            float z = zbuffer[y * width + x];
            if (std::isfinite(z)) {
                float normalized = 1.0f - (z - minZ) / range;
                uint8_t shade = (uint8_t)(std::clamp(normalized, 0.0f, 1.0f) * 255.0f);
                outImg.set(x, y, { shade, shade, shade });
            }
        }
    }
}

int main(int argc, char** argv) {
    const int width = 700;
    const int height = 700;

    // Хачу роблакс загрузииититьь
    std::string objPath = findModelPath(argc, argv);
    std::cout << "Loading model: " << objPath << "...\n";

    Model model;
    if (!model.load(objPath)) {
        std::cerr << "Failed to load model!\n";
        return 1;
    }
    std::cout << "Loaded: " << model.verts.size() << " verts, "
              << model.faces.size() << " triangles, "
              << model.materials.size() << " materials\n";
    std::cout << "LMB - rotate, Wheel - zoom, T - textures, Z - zbuffer, Space - light, S - save, Esc - exit\n";

    // Создаём буферы цвета, глубины и окно
    Image colorBuffer(width, height, { 28, 32, 42 });
    Image depthBufferImg(width, height, { 0, 0, 0 });
    std::vector<float> zbuffer(width * height);
    Mat4 viewport = makeViewportMatrix(width, height);

    float yaw = 0.0f;
    float pitch = 0.10f;
    float distance = 2.9f;
    bool useTexture = true;
    bool showZBuffer = false;
    bool orbitLight = false;
    float lightAngle = 0.6f;
    bool needRender = true;
    bool firstFrameSaved = false;

    Window window(width, height, "OpenGL at Home");

    // Роблакс моделька рендерииитьсяя
    while (window.isOpen) {
        window.pollEvents();

        if (window.dragDeltaX != 0.0f || window.dragDeltaY != 0.0f) {
            yaw -= window.dragDeltaX * 0.01f;
            pitch = std::clamp(pitch + window.dragDeltaY * 0.01f, -1.3f, 1.3f);
            needRender = true;
        }

        if (window.wheelDelta != 0.0f) {
            distance = std::clamp(distance - window.wheelDelta * 0.25f, 1.4f, 6.0f);
            needRender = true;
        }

        bool saveNow = false;
        if (window.lastKeyPressed == 'T') {
            useTexture = !useTexture;
            needRender = true;
        } else if (window.lastKeyPressed == 'Z') {
            showZBuffer = !showZBuffer;
            needRender = true;
        } else if (window.lastKeyPressed == ' ') {
            orbitLight = !orbitLight;
        } else if (window.lastKeyPressed == 'S') {
            saveNow = true;
            needRender = true;
        }

        if (orbitLight) {
            lightAngle += 0.06f;
            needRender = true;
        }

        if (needRender) {
            colorBuffer.clear({ 28, 32, 42 });
            std::fill(zbuffer.begin(), zbuffer.end(), std::numeric_limits<float>::infinity());

            Vec3 camPos(
                distance * std::cos(pitch) * std::sin(yaw),
                distance * std::sin(pitch),
                distance * std::cos(pitch) * std::cos(yaw)
            );

            Camera camera(camPos, Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), 45.0f, (float)width / height, 0.1f, 100.0f);

            // Шейдер Фонга
            PhongShader shader;
            shader.model = &model;
            shader.viewMat = camera.getViewMatrix();
            shader.projMat = camera.getProjectionMatrix();
            shader.cameraPos = camera.position;
            shader.lightPos = Vec3(std::sin(lightAngle) * 3.5f, 2.8f, std::cos(lightAngle) * 3.5f);
            shader.useTexture = useTexture;

            // Треугольнике)) Знаете ли вы про правило трёх опор в скалолазании?
            for (int i = 0; i < (int)model.faces.size(); ++i) {
                Vec4 clipCoords[3];
                for (int j = 0; j < 3; ++j) {
                    clipCoords[j] = shader.vertex(i, j);
                }
                drawTriangle(clipCoords, viewport, shader, colorBuffer, zbuffer);
            }

            if (showZBuffer) {
                buildZBufferImage(zbuffer, width, height, depthBufferImg);
                window.present(depthBufferImg);
            } else {
                window.present(colorBuffer);
            }

            needRender = false;
        } else {
            Sleep(10);
        }
    }

    return 0;
}
