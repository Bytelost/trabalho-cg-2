#pragma once

#include "winged_edge/winged_edge.hpp"

#include <filesystem>

namespace geometry {

// Carrega um modelo TXT na malha fornecida
void loadMesh(const std::filesystem::path& path, WingedEdgeMesh& mesh);

}
