#pragma once

#include "winged_edge/winged_edge.hpp"

#include <array>

struct ColorRGB {
    double red;
    double green;
    double blue;
};

struct Material {
    ColorRGB ambient;
    ColorRGB diffuse;
    ColorRGB specular;
    double shininess;
};

struct SceneObject {
    geometry::WingedEdgeMesh mesh{};
    Material material;
};

struct PointLight {
    std::array<double, 3> position;
    ColorRGB intensity;
};

extern SceneObject cube;
extern SceneObject tetrahedron;
extern SceneObject sphere;
extern PointLight sun;
