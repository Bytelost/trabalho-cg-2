#pragma once

#include "object.hpp"

namespace color::detail {

// Direções no universo usadas nos produtos escalares da iluminação
using Vector3 = std::array<double, 3>;

Vector3 unit(const Vector3& direction);
double dot(const Vector3& a, const Vector3& b);

// A parcela ambiente é RGB e os termos direcionais retornam fatores angulares
ColorRGB calculateAmbient(const ColorRGB& reflectance, const ColorRGB& ambientLight);
double calculateDiffuse(const Vector3& normal, const Vector3& lightDirection);
double calculateSpecular(const Vector3& normal, const Vector3& lightDirection, const Vector3& viewDirection, double diffuse, double shininess);

}
