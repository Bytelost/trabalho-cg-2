#pragma once

#include "object.hpp"

namespace color {

ColorRGB calculateLighting(
    const geometry::Vertex& point,
    const std::array<double, 3>& normal,
    const std::array<double, 3>& viewDirection,
    const Material& material,
    const PointLight& light,
    const ColorRGB& ambientLight);

}
