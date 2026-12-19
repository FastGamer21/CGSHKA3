// ЗНАЕТЕ МНЕ ЧЁ-ТО ОООООЧЕНЬ ЛЕНЬ СЧИТАТЬ САМОМУ, ПОЭТОМУ ТРЕПЕЩИ ПЭРРИ УТКОНОС, Я ИЗОБРЁЛ ЧИСЛАРАТОР!11!!
#pragma once

#include <algorithm>
#include <cmath>

constexpr float PI = 3.14159265358979323846f;

inline float toRadians(float degrees) {
    return degrees * PI / 180.0f;
}

struct Vec2 {
    float x = 0.0f, y = 0.0f;

    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}

    Vec2 operator+(const Vec2& v) const { return { x + v.x, y + v.y }; }
    Vec2 operator-(const Vec2& v) const { return { x - v.x, y - v.y }; }
    Vec2 operator*(float s) const { return { x * s, y * s }; }
};

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;

    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& v) const { return { x + v.x, y + v.y, z + v.z }; }
    Vec3 operator-(const Vec3& v) const { return { x - v.x, y - v.y, z - v.z }; }
    Vec3 operator-() const { return { -x, -y, -z }; }
    Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
    Vec3 operator*(const Vec3& v) const { return { x * v.x, y * v.y, z * v.z }; }
    Vec3 operator/(float s) const { return { x / s, y / s, z / s }; }

    float length() const { return std::sqrt(x * x + y * y + z * z); }
};

struct Vec4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;

    Vec4() = default;
    Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    Vec4(const Vec3& v, float w) : x(v.x), y(v.y), z(v.z), w(w) {}

    Vec3 xyz() const { return { x, y, z }; }
};

// ОАОАОАОАОАО МОЙ ДОТИК)))))
inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// ММММММ КРОСССИИИКККСОСИК))))
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

// ФУУУФФФ НОРМАЛИЗИРУЕМ УЛЬТРАНАСИЛИЕ))))
inline Vec3 normalize(const Vec3& v) {
    float len = v.length();
    if (len < 1e-8f) return { 0.0f, 0.0f, 0.0f };
    return v / len;
}

inline Vec3 reflectLight(const Vec3& l, const Vec3& n) {
    return n * (2.0f * dot(l, n)) - l;
}

struct Mat4 {
    float m[4][4] = {};

    static Mat4 identity() {
        Mat4 res;
        res.m[0][0] = 1.0f;
        res.m[1][1] = 1.0f;
        res.m[2][2] = 1.0f;
        res.m[3][3] = 1.0f;
        return res;
    }

    static Mat4 translate(float tx, float ty, float tz) {
        Mat4 res = identity();
        res.m[0][3] = tx;
        res.m[1][3] = ty;
        res.m[2][3] = tz;
        return res;
    }

    static Mat4 scale(float sx, float sy, float sz) {
        Mat4 res = identity();
        res.m[0][0] = sx;
        res.m[1][1] = sy;
        res.m[2][2] = sz;
        return res;
    }

    static Mat4 rotateY(float angleRad) {
        Mat4 res = identity();
        float c = std::cos(angleRad);
        float s = std::sin(angleRad);
        res.m[0][0] = c;
        res.m[0][2] = s;
        res.m[2][0] = -s;
        res.m[2][2] = c;
        return res;
    }

    Mat4 operator*(const Mat4& b) const {
        Mat4 res;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += m[i][k] * b.m[k][j];
                }
                res.m[i][j] = sum;
            }
        }
        return res;
    }

    Vec4 operator*(const Vec4& v) const {
        return {
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
            m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w
        };
    }
};
