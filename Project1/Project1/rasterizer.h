#pragma once

#include <algorithm>
#include <cmath>
#include <vector>
#include "image.h"
#include "math.h"
#include "shader.h"

inline Vec3 barycentric(const Vec2& A, const Vec2& B, const Vec2& C, const Vec2& P) {
    Vec3 u = cross(
        Vec3(C.x - A.x, B.x - A.x, A.x - P.x),
        Vec3(C.y - A.y, B.y - A.y, A.y - P.y)
    );

    if (std::abs(u.z) < 1e-6f) {
        return { -1.0f, 1.0f, 1.0f };
    }

    return {
        1.0f - (u.x + u.y) / u.z,
        u.y / u.z,
        u.x / u.z
    };
}

// Растеризация треугольнике
inline void drawTriangle(const Vec4 clip[3], const Mat4& viewport, IShader& shader, Image& image, std::vector<float>& zbuffer) {
    if (clip[0].w <= 1e-4f || clip[1].w <= 1e-4f || clip[2].w <= 1e-4f) {
        return;
    }

    // А перспективы вообще есть какие-то?((((
    Vec2 screenPts[3];
    float ndcZ[3];
    for (int i = 0; i < 3; ++i) {
        Vec3 ndc = clip[i].xyz() / clip[i].w;
        Vec4 screen = viewport * Vec4(ndc, 1.0f);
        screenPts[i] = { screen.x, screen.y };
        ndcZ[i] = ndc.z;
    }

    // С КАДРА УШЛИ ЕСЛИ ВАС КАМЕРА НЕ СНИМАЕТ!1!!!
    float signedArea = (screenPts[1].x - screenPts[0].x) * (screenPts[2].y - screenPts[0].y)
                     - (screenPts[1].y - screenPts[0].y) * (screenPts[2].x - screenPts[0].x);
    if (signedArea <= 0.0f) {
        return;
    }

    // Bounding box
    int minX = std::max(0, (int)std::floor(std::min({ screenPts[0].x, screenPts[1].x, screenPts[2].x })));
    int maxX = std::min(image.width - 1, (int)std::ceil(std::max({ screenPts[0].x, screenPts[1].x, screenPts[2].x })));
    int minY = std::max(0, (int)std::floor(std::min({ screenPts[0].y, screenPts[1].y, screenPts[2].y })));
    int maxY = std::min(image.height - 1, (int)std::ceil(std::max({ screenPts[0].y, screenPts[1].y, screenPts[2].y })));

    // Пиксели надо бы зачекать после этой ну как там её блин "ограничевающей коробки"
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            Vec2 P(x + 0.5f, y + 0.5f);

            Vec3 bcScreen = barycentric(screenPts[0], screenPts[1], screenPts[2], P);
            if (bcScreen.x < 0.0f || bcScreen.y < 0.0f || bcScreen.z < 0.0f) {
                continue;
            }

            // Не дай бог текстура поплывёт иначе Я крышой ПОПЛЫВУ НА-
            Vec3 bcClip(
                bcScreen.x / clip[0].w,
                bcScreen.y / clip[1].w,
                bcScreen.z / clip[2].w
            );
            bcClip = bcClip / (bcClip.x + bcClip.y + bcClip.z);

            // Глубина пиписеля
            float depth = ndcZ[0] * bcScreen.x + ndcZ[1] * bcScreen.y + ndcZ[2] * bcScreen.z;
            if (depth < -1.0f || depth > 1.0f) {
                continue;
            }

            int idx = y * image.width + x;
            if (depth >= zbuffer[idx]) {
                continue;
            }

            Color color;
            bool discard = shader.fragment(bcClip, color);
            if (!discard) {
                zbuffer[idx] = depth;
                image.set(x, y, color);
            }
        }
    }
}
