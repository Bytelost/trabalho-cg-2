#pragma once

#include "winged_edge/winged_edge.hpp"

#include <vector>

namespace pipeline {

// Limites do volume ortográfico no sistema da câmera
inline constexpr double left = -8.0;
inline constexpr double right = 8.0;
inline constexpr double bottom = -4.5;
inline constexpr double top = 4.5;
inline constexpr double near = 1.0;
inline constexpr double far = 30.0;

// Posição e tamanho da região de desenho em pixels
inline constexpr double viewportX = 0.0;
inline constexpr double viewportY = 0.0;
inline constexpr double viewportWidth = 1280.0;
inline constexpr double viewportHeight = 720.0;

// Devolve XY contínuo em pixels e Z normalizado preservando os índices originais
std::vector<geometry::Vertex> worldToScreen(const std::vector<geometry::Vertex>& vertices);

}
