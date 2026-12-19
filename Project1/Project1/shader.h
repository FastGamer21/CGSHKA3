#pragma once

#include <algorithm>
#include <cmath>
#include "image.h"
#include "math.h"
#include "model.h"

struct IShader {
    virtual ~IShader() = default;
    virtual Vec4 vertex(int iface, int ivertex) = 0;
    virtual bool fragment(const Vec3& bc, Color& outColor) = 0;
};

// Шейдере и фонге))
struct PhongShader : public IShader {
    const Model* model = nullptr;
    Mat4 modelMat = Mat4::identity();
    Mat4 viewMat = Mat4::identity();
    Mat4 projMat = Mat4::identity();

    Vec3 lightPos = { 2.0f, 3.0f, 3.0f };
    Vec3 cameraPos = { 0.0f, 0.0f, 3.0f };

    float ambientStrength = 0.25f;
    float diffuseStrength = 0.80f;
    float specularStrength = 0.35f;
    float shininess = 32.0f;
    bool useTexture = true;

    Vec3 varyingWorldPos[3];
    Vec3 varyingNormal[3];
    Vec2 varyingUV[3];
    int currentMaterial = -1;

    Vec4 vertex(int iface, int ivertex) override {
        const Face& face = model->faces[iface];
        currentMaterial = face.materialId;

        Vec3 localPos = model->verts[face.v[ivertex]];

        // Берём нормаль из .obj либо чё-то сами считаем 
        Vec3 localNormal;
        if (face.vn[ivertex] >= 0 && face.vn[ivertex] < (int)model->normals.size()) {
            localNormal = model->normals[face.vn[ivertex]];
        } else {
            Vec3 v0 = model->verts[face.v[0]];
            Vec3 v1 = model->verts[face.v[1]];
            Vec3 v2 = model->verts[face.v[2]];
            localNormal = normalize(cross(v1 - v0, v2 - v0));
        }

        Vec2 uv = { 0.0f, 0.0f };
        if (face.vt[ivertex] >= 0 && face.vt[ivertex] < (int)model->uvs.size()) {
            uv = model->uvs[face.vt[ivertex]];
        }

        Vec4 worldPos4 = modelMat * Vec4(localPos, 1.0f);
        varyingWorldPos[ivertex] = worldPos4.xyz();
        varyingNormal[ivertex] = normalize((modelMat * Vec4(localNormal, 0.0f)).xyz());
        varyingUV[ivertex] = uv;

        return projMat * (viewMat * worldPos4);
    }
    // Интерполяшка + фонге))
    bool fragment(const Vec3& bc, Color& outColor) override {
        Vec3 worldPos = varyingWorldPos[0] * bc.x + varyingWorldPos[1] * bc.y + varyingWorldPos[2] * bc.z;
        Vec3 normal = normalize(varyingNormal[0] * bc.x + varyingNormal[1] * bc.y + varyingNormal[2] * bc.z);
        Vec2 uv = varyingUV[0] * bc.x + varyingUV[1] * bc.y + varyingUV[2] * bc.z;

        Vec3 baseColor = useTexture
            ? model->sampleDiffuse(currentMaterial, uv).toVec3()
            : Vec3(0.8f, 0.8f, 0.8f);

        Vec3 n = normal;
        Vec3 l = normalize(lightPos - worldPos);
        Vec3 v = normalize(cameraPos - worldPos);
        Vec3 r = reflectLight(l, n);

        Vec3 ambient = baseColor * ambientStrength;

        float diff = std::max(0.0f, dot(n, l));
        Vec3 diffuse = baseColor * (diffuseStrength * diff);

        float spec = 0.0f;
        if (diff > 0.0f) {
            spec = std::pow(std::max(0.0f, dot(v, r)), shininess);
        }
        Vec3 specular = Vec3(1.0f, 1.0f, 1.0f) * (specularStrength * spec);

        outColor = Color::fromVec3(ambient + diffuse + specular);
        return false;
    }
};
