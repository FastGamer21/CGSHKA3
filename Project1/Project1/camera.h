#pragma once

#include <cmath>
#include "math.h"

class Camera {
public:
    Vec3 position;
    Vec3 target;
    Vec3 up;

    float fovYDegrees;
    float aspect;
    float zNear;
    float zFar;

    Camera(Vec3 pos, Vec3 target, Vec3 up, float fovYDegrees, float aspect, float zNear, float zFar)
        : position(pos), target(target), up(up),
          fovYDegrees(fovYDegrees), aspect(aspect), zNear(zNear), zFar(zFar) {}
    // ЫЫЫЫЫЫАААААААА КРООСССССС И NORMILIZE ЫААААА (Типо Кросс из NFS MOST WANTED?????)
    Mat4 getViewMatrix() const {
        Vec3 zAxis = normalize(position - target);
        Vec3 xAxis = normalize(cross(up, zAxis));
        Vec3 yAxis = cross(zAxis, xAxis);
        // ЫЫЫЫЫЫАААААААА DOT ДОООООООООТТТТТТТТ (Долговременная огневая точка)
        Mat4 view = Mat4::identity();
        view.m[0][0] = xAxis.x; view.m[0][1] = xAxis.y; view.m[0][2] = xAxis.z; view.m[0][3] = -dot(xAxis, position);
        view.m[1][0] = yAxis.x; view.m[1][1] = yAxis.y; view.m[1][2] = yAxis.z; view.m[1][3] = -dot(yAxis, position);
        view.m[2][0] = zAxis.x; view.m[2][1] = zAxis.y; view.m[2][2] = zAxis.z; view.m[2][3] = -dot(zAxis, position);
        return view;
    }

    Mat4 getProjectionMatrix() const {
        float f = 1.0f / std::tan(toRadians(fovYDegrees) * 0.5f);

        Mat4 proj;
        proj.m[0][0] = f / aspect;
        proj.m[1][1] = f;
        proj.m[2][2] = (zFar + zNear) / (zNear - zFar);
        proj.m[2][3] = (2.0f * zFar * zNear) / (zNear - zFar);
        proj.m[3][2] = -1.0f;
        return proj;
    }
};

inline Mat4 makeViewportMatrix(int width, int height) {
    Mat4 vp = Mat4::identity();
    vp.m[0][0] = width * 0.5f;
    vp.m[0][3] = width * 0.5f;
    vp.m[1][1] = height * 0.5f;
    vp.m[1][3] = height * 0.5f;
    return vp;
}
