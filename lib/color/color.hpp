#pragma once

#include "object.hpp"

namespace color {

// Retorna as três componentes de luz somadas para um vértice no universo
ColorRGB calculateLighting(
    const geometry::Vertex& point,
    const std::array<double, 3>& normal,
    const std::array<double, 3>& viewDirection,
    const Material& material,
    const PointLight& light,
    const ColorRGB& ambientLight);

// A ordem das cores segue os índices originais da malha para uso no recorte
std::vector<ColorRGB> calculateVertexColors(
    const SceneObject& object, const PointLight& light, const ColorRGB& ambientLight,
    const std::array<double, 3>& viewDirection);

}
