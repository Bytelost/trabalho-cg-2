#pragma once

#include "object.hpp"

namespace color::detail {

using Vector3 = std::array<double, 3>;

Vector3 unit(const Vector3& direction);
double dot(const Vector3& a, const Vector3& b);

ColorRGB calculateAmbient(const ColorRGB& reflectance, const ColorRGB& ambientLight);
double calculateDiffuse(const Vector3& normal, const Vector3& lightDirection);
double calculateSpecular(const Vector3& normal, const Vector3& lightDirection, const Vector3& viewDirection, double diffuse, double shininess);

}
