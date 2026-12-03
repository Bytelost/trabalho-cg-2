/**
 * @file
 * @brief Cálculo da iluminação RGB em um ponto da superfície
 * @details A unidade 8 das Aulas de CG separa a luz ambiente da luz direta
 * A atenuação da fonte pontual segue a seção 8.1.3 e preserva o termo ambiente
 */

#include "color.hpp"

#include "lighting_terms.hpp"
#include <algorithm>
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
 * @param light Fonte pontual com posição, intensidade RGB e coeficientes de atenuação
 * @pre A fonte possui c1 positivo e c2 e c3 não negativos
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
    // Calcula Ia = Ila × Ka uma vez por vértice, independentemente da posição do Sol
    const auto ambient = detail::calculateAmbient(material.ka, ambientLight);

    // A diferença entre a posição da fonte e a do vértice fornece o vetor L e sua distância
    const detail::Vector3 toLight{light.position[0] - point.x, light.position[1] - point.y,
                                  light.position[2] - point.z};
    const double distance = std::hypot(toLight[0], toLight[1], toLight[2]);
    if (distance == 0.0) {
        // No centro da fonte a direção de incidência é indefinida
        return ambient;
    }
    const detail::Vector3 direction{toLight[0] / distance, toLight[1] / distance, toLight[2] / distance};
    const auto normalDirection = detail::unit(normal);

    // Avalia Lambert e o reflexo especular com vetores no mesmo sistema do universo
    const double diffuse = detail::calculateDiffuse(normalDirection, direction);
    const double specular = detail::calculateSpecular(normalDirection, direction, viewDirection,
                                                       diffuse, material.shininess);

    // Limita a atenuação a um e aplica a perda por distância somente à luz direta
    const auto& [c1, c2, c3] = light.attenuation;
    const double attenuation = std::min(1.0, 1.0 / (c1 + c2 * distance + c3 * distance * distance));
    const auto channel = [&](double ambientColor, double kd, double ks, double intensity) {
        return ambientColor + attenuation * intensity * (kd * diffuse + ks * specular);
    };

    return {
        channel(ambient.red, material.kd.red, material.ks.red, light.intensity.red),
        channel(ambient.green, material.kd.green, material.ks.green, light.intensity.green),
        channel(ambient.blue, material.kd.blue, material.ks.blue, light.intensity.blue),
    };
}

}
