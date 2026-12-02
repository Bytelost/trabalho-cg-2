/**
 * @file
 * @brief Contribuição ambiente da iluminação
 */

#include "lighting_terms.hpp"

namespace color::detail {

/**
 * @brief Calcula a reflexão ambiente em cada canal RGB
 * @param reflectance Coeficientes de reflexão ambiente
 * @param ambientLight Intensidade ambiente da cena
 * @return Cor ambiente refletida pela superfície
 */
ColorRGB calculateAmbient(const ColorRGB& reflectance, const ColorRGB& ambientLight) {
    return {
        reflectance.red * ambientLight.red,
        reflectance.green * ambientLight.green,
        reflectance.blue * ambientLight.blue,
    };
}

}
