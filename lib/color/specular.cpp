/**
 * @file
 * @brief Contribuição especular da iluminação
 */

#include "lighting_terms.hpp"

#include <algorithm>
#include <cmath>

namespace color::detail {

/**
 * @brief Calcula o brilho especular na direção do observador
 * @param normal Normal unitária da superfície
 * @param lightDirection Direção unitária para a luz
 * @param viewDirection Direção para o observador
 * @param diffuse Fator de incidência da luz na superfície
 * @param shininess Expoente especular do material
 * @return Fator especular entre zero e um
 */
double calculateSpecular(const Vector3& normal, const Vector3& lightDirection, const Vector3& viewDirection, double diffuse, double shininess) {
    // Calcula o reflexo apenas se a luz atinge a frente da superfície
    if (diffuse <= 0.0) {
        return 0.0;
    }

    // Constrói R pela reflexão de L em torno da normal unitária da superfície
    const Vector3 reflected{
        2.0 * diffuse * normal[0] - lightDirection[0],
        2.0 * diffuse * normal[1] - lightDirection[1],
        2.0 * diffuse * normal[2] - lightDirection[2],
    };

    // Aplica o expoente do material ao alinhamento com o observador
    const double alignment = std::clamp(dot(reflected, unit(viewDirection)), 0.0, 1.0);
    return alignment > 0.0 ? std::pow(alignment, shininess) : 0.0;
}

}
