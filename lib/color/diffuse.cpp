/**
 * @file
 * @brief Contribuição difusa da iluminação
 */

#include "lighting_terms.hpp"

#include <algorithm>

namespace color::detail {

/**
 * @brief Calcula o fator difuso pela regra do cosseno de Lambert
 * @param normal Normal unitária da superfície
 * @param lightDirection Direção unitária para a luz
 * @return Fator difuso entre zero e um
 */
double calculateDiffuse(const Vector3& normal, const Vector3& lightDirection) {
    // Zera a contribuição quando a luz fica atrás da superfície
    return std::clamp(dot(normal, lightDirection), 0.0, 1.0);
}

}
