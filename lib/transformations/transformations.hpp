#pragma once

#include "winged_edge/winged_edge.hpp"

#include <vector>

namespace geometry {

void translate(double dx, double dy, double dz, std::vector<Vertex>& vertices);

void scale(double sx, double sy, double sz, std::vector<Vertex>& vertices);

void rotateX(double degrees, std::vector<Vertex>& vertices);
void rotateY(double degrees, std::vector<Vertex>& vertices);
void rotateZ(double degrees, std::vector<Vertex>& vertices);

}
