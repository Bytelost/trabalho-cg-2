/**
 * @file
 * @brief Cálculo da iluminação RGB em um ponto da superfície
 */

#include "color.hpp"

#include "lighting_terms.hpp"
#include <cmath>

namespace color::detail {

/**
 * @brief Normaliza uma direção e representa comprimento inválido com o vetor nulo
 * @param direction Vetor no espaço do universo
 * @return Direção unitária ou vetor nulo
 */
Vector3 unit(const Vector3& direction) {
    const double length = std::hypot(direction[0], direction[1], direction[2]);
    if (length == 0.0 || !std::isfinite(length)) {
        return {};
    }
    return {direction[0] / length, direction[1] / length, direction[2] / length};
}

/**
 * @brief Calcula o produto escalar entre duas direções
 * @param a Primeira direção
 * @param b Segunda direção
 * @return Soma dos produtos das componentes
 */
double dot(const Vector3& a, const Vector3& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

}

namespace color {

/**
 * @brief Soma as contribuições ambiente, difusa e especular em um ponto
 * @param point Posição do ponto no universo
 * @param normal Normal da superfície no ponto
 * @param viewDirection Direção do ponto para o observador
 * @param material Coeficientes RGB e expoente especular da superfície
 * @param light Fonte de luz pontual em coordenadas do universo
 * @param ambientLight Intensidade ambiente da cena em RGB
 * @return Intensidade RGB linear antes da conversão para a faixa de exibição
 */
ColorRGB calculateLighting(
    const geometry::Vertex& point,
    const std::array<double, 3>& normal,
    const std::array<double, 3>& viewDirection,
    const Material& material,
    const PointLight& light,
    const ColorRGB& ambientLight) {
    // Obtém a normal unitária e a direção do ponto para a fonte
    const auto normalDirection = detail::unit(normal);
    const auto lightDirection = detail::unit({
        light.position[0] - point.x,
        light.position[1] - point.y,
        light.position[2] - point.z,
    });
    // Obtém os termos ambiente, difuso e especular do vértice
    const auto ambient = detail::calculateAmbient(material.ambient, ambientLight);
    const double diffuse = detail::calculateDiffuse(normalDirection, lightDirection);
    const double specular = detail::calculateSpecular(
        normalDirection, lightDirection, viewDirection, diffuse, material.shininess);

    // Soma a contribuição ambiente e a contribuição da luz direta por canal
    const auto channel = [diffuse, specular](double ambientColor, double kd, double ks, double intensity) {
        return ambientColor + intensity * (kd * diffuse + ks * specular);
    };

    return {
        channel(ambient.red, material.diffuse.red, material.specular.red, light.intensity.red),
        channel(ambient.green, material.diffuse.green, material.specular.green, light.intensity.green),
        channel(ambient.blue, material.diffuse.blue, material.specular.blue, light.intensity.blue),
    };
}

}
