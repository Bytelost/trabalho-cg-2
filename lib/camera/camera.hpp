#pragma once

#include "winged_edge/winged_edge.hpp"

#include <array>
#include <vector>

namespace camera {

// Coordenadas e direções tridimensionais no universo
using Vector3 = std::array<double, 3>;

// Posição fixa da câmera no universo
inline constexpr Vector3 VRP{3.0, 2.0, 10.0};

// Alvo da câmera e direção de referência para cima
inline constexpr Vector3 P{0.0, 0.0, 0.0};
inline constexpr Vector3 viewUp{0.0, 1.0, 0.0};

std::vector<geometry::Vertex> worldToCamera(const std::vector<geometry::Vertex>& vertices);

}
