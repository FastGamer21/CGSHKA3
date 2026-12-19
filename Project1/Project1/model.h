#pragma once

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "image.h"
#include "math.h"

struct Material {
    std::string name;
    Vec3 kd = { 0.8f, 0.8f, 0.8f };
    Image diffuseMap;
    bool hasTexture = false;
};

struct Face {
    int v[3] = { -1, -1, -1 };
    int vt[3] = { -1, -1, -1 };
    int vn[3] = { -1, -1, -1 };
    int materialId = -1;
};

class Model {
public:
    std::vector<Vec3> verts;
    std::vector<Vec2> uvs;
    std::vector<Vec3> normals;
    std::vector<Face> faces;
    std::vector<Material> materials;

    bool load(const std::string& objPath) {
        std::ifstream file(objPath);
        if (!file.is_open()) {
            std::cerr << "Cannot open OBJ file: " << objPath << "\n";
            return false;
        }

        std::filesystem::path baseDir = std::filesystem::path(objPath).parent_path();
        std::unordered_map<std::string, int> materialIndex;
        int currentMaterial = -1;

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;

            std::istringstream iss(line);
            std::string prefix;
            iss >> prefix;

            if (prefix == "v") {
                Vec3 p;
                iss >> p.x >> p.y >> p.z;
                verts.push_back(p);
            } else if (prefix == "vt") {
                Vec2 uv;
                iss >> uv.x >> uv.y;
                uvs.push_back(uv);
            } else if (prefix == "vn") {
                Vec3 n;
                iss >> n.x >> n.y >> n.z;
                normals.push_back(normalize(n));
            } else if (prefix == "mtllib") {
                std::string mtlName;
                std::getline(iss >> std::ws, mtlName);
                if (!mtlName.empty() && mtlName.back() == '\r') mtlName.pop_back();
                loadMTL((baseDir / mtlName).string(), baseDir, materialIndex);
            } else if (prefix == "usemtl") {
                std::string mtlName;
                iss >> mtlName;
                auto it = materialIndex.find(mtlName);
                currentMaterial = (it != materialIndex.end()) ? it->second : -1;
            } else if (prefix == "f") {
                std::vector<int> fv, fvt, fvn;
                std::string token;
                while (iss >> token) {
                    int vi = -1, ti = -1, ni = -1;
                    parseFaceVertex(token, vi, ti, ni);
                    fv.push_back(vi);
                    fvt.push_back(ti);
                    fvn.push_back(ni);
                }
                // Триангуляция веером: если в грани 3 вершины — 1 треугольник, если 4 — 2 треугольника
                for (size_t i = 1; i + 1 < fv.size(); ++i) {
                    Face f;
                    f.v[0] = fv[0];
                    f.v[1] = fv[i];
                    f.v[2] = fv[i + 1];
                    f.vt[0] = fvt[0];
                    f.vt[1] = fvt[i];
                    f.vt[2] = fvt[i + 1];
                    f.vn[0] = fvn[0];
                    f.vn[1] = fvn[i];
                    f.vn[2] = fvn[i + 1];
                    f.materialId = currentMaterial;
                    faces.push_back(f);
                }
            }
        }

        normalizeToUnitBox();
        return !verts.empty() && !faces.empty();
    }

    Color sampleDiffuse(int materialId, Vec2 uv) const {
        if (materialId >= 0 && materialId < (int)materials.size()) {
            const Material& mat = materials[materialId];
            if (mat.hasTexture) {
                return mat.diffuseMap.sample(uv.x, uv.y);
            }
            return Color::fromVec3(mat.kd);
        }
        return { 200, 200, 200 };
    }

private:
    static int fixIndex(int idx, int count) {
        if (idx > 0) return idx - 1;
        if (idx < 0) return count + idx;
        return -1;
    }

    void parseFaceVertex(const std::string& token, int& vi, int& ti, int& ni) const {
        size_t s1 = token.find('/');
        if (s1 == std::string::npos) {
            vi = fixIndex(std::stoi(token), (int)verts.size());
            return;
        }
        vi = fixIndex(std::stoi(token.substr(0, s1)), (int)verts.size());

        size_t s2 = token.find('/', s1 + 1);
        if (s2 == std::string::npos) {
            if (s1 + 1 < token.size()) {
                ti = fixIndex(std::stoi(token.substr(s1 + 1)), (int)uvs.size());
            }
        } else {
            if (s2 > s1 + 1) {
                ti = fixIndex(std::stoi(token.substr(s1 + 1, s2 - s1 - 1)), (int)uvs.size());
            }
            if (s2 + 1 < token.size()) {
                ni = fixIndex(std::stoi(token.substr(s2 + 1)), (int)normals.size());
            }
        }
    }

    void loadMTL(const std::string& mtlPath, const std::filesystem::path& baseDir, std::unordered_map<std::string, int>& materialIndex) {
        std::ifstream file(mtlPath);
        if (!file.is_open()) {
            std::cerr << "Warning: cannot open MTL file: " << mtlPath << "\n";
            return;
        }

        int cur = -1;
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream iss(line);
            std::string prefix;
            iss >> prefix;

            if (prefix == "newmtl") {
                Material mat;
                iss >> mat.name;
                cur = (int)materials.size();
                materialIndex[mat.name] = cur;
                materials.push_back(mat);
            } else if (cur >= 0 && prefix == "Kd") {
                iss >> materials[cur].kd.x >> materials[cur].kd.y >> materials[cur].kd.z;
            } else if (cur >= 0 && prefix == "map_Kd") {
                std::string texName;
                std::getline(iss >> std::ws, texName);
                if (!texName.empty() && texName.back() == '\r') texName.pop_back();
                std::string texPath = (baseDir / texName).string();
                materials[cur].hasTexture = materials[cur].diffuseMap.load(texPath);
            }
        }
    }

    // Центрируем модель в (0, 0, 0) и масштабируем в [-1, 1]
    void normalizeToUnitBox() {
        if (verts.empty()) return;

        Vec3 minP(std::numeric_limits<float>::max(),
                  std::numeric_limits<float>::max(),
                  std::numeric_limits<float>::max());
        Vec3 maxP(-std::numeric_limits<float>::max(),
                  -std::numeric_limits<float>::max(),
                  -std::numeric_limits<float>::max());

        for (const Vec3& v : verts) {
            minP.x = std::min(minP.x, v.x);
            minP.y = std::min(minP.y, v.y);
            minP.z = std::min(minP.z, v.z);
            maxP.x = std::max(maxP.x, v.x);
            maxP.y = std::max(maxP.y, v.y);
            maxP.z = std::max(maxP.z, v.z);
        }

        Vec3 center = (minP + maxP) * 0.5f;
        Vec3 size = maxP - minP;
        float maxExtent = std::max({ size.x, size.y, size.z });
        float scale = (maxExtent > 1e-6f) ? (2.0f / maxExtent) : 1.0f;

        for (Vec3& v : verts) {
            v = (v - center) * scale;
        }
    }
};
