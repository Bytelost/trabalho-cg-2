#pragma once

#include "object.hpp"
#include "winged_edge/winged_edge.hpp"

#include <array>
#include <vector>

namespace cut {

// Posições correspondentes no universo e na tela com profundidade normalizada
struct ClippedVertex {
    geometry::Vertex world;
    std::array<double, 3> screen;
    ColorRGB color;
};

// Contorno recortado com o índice da face original
struct ClippedFace {
    geometry::Index sourceFace;
    std::vector<ClippedVertex> vertices;
};

std::vector<ClippedFace> clipMesh(const geometry::WingedEdgeMesh& mesh, const std::vector<ColorRGB>& colors = {});

}
