#pragma once

#include "object.hpp"
#include "winged_edge/winged_edge.hpp"

#include <array>
#include <vector>

namespace cut {

// Posições correspondentes no universo e na tela com profundidade normalizada
struct ClippedVertex {
    geometry::Vertex world; // Posição no universo antes do mapeamento para a tela
    std::array<double, 3> screen; // X e Y contínuos em pixels e profundidade entre zero e um após o recorte
    ColorRGB color; // RGB por vértice ou interpolado sobre a aresta
};

// Contorno recortado com o índice da face original
struct ClippedFace {
    geometry::Index sourceFace;
    std::vector<ClippedVertex> vertices;
};

// Cada contorno resultante informa a face de origem e traz as interseções em ordem
std::vector<ClippedFace> clipMesh(const geometry::WingedEdgeMesh& mesh, const std::vector<ColorRGB>& colors = {});

}
