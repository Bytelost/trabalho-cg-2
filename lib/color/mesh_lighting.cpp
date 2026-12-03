/**
 * @file
 * @brief Iluminação dos vértices de uma malha Winged Edge
 * @details O sombreamento Gouraud da seção 8.2.2 começa com a média das normais incidentes
 * A normalização da soma fornece a mesma direção que a normalização da média
 * Cada face fornece uma direção unitária para que áreas maiores não ganhem peso extra
 */

#include "color.hpp"
#include "lighting_terms.hpp"

namespace color {

/**
 * @brief Calcula a cor de cada vértice original com a média das normais incidentes
 * @param object Malha e material do objeto
 * @param light Fonte pontual no centro do Sol em coordenadas do universo
 * @param ambientLight Intensidade ambiente em RGB
 * @param viewDirection Direção para o observador
 * @return Cores na ordem dos vértices da malha
 */
std::vector<ColorRGB> calculateVertexColors(
    const SceneObject& object, const PointLight& light, const ColorRGB& ambientLight,
    const std::array<double, 3>& viewDirection) {
    const auto& mesh = object.mesh;
    // Acumula uma normal por índice para que faces adjacentes compartilhem a iluminação
    std::vector<detail::Vector3> normals(mesh.vertices.size());
    for (geometry::Index face = 0; face < mesh.faces.size(); ++face) {
        const auto indices = geometry::faceVertexIndices(mesh, face);

        // A ordem do TXT orienta os triângulos do leque a partir do primeiro vértice
        const auto& p1 = mesh.vertices[indices.front()];
        detail::Vector3 normal{};
        for (std::size_t i = 1; i + 1 < indices.size(); ++i) {
            const auto& p2 = mesh.vertices[indices[i]];
            const auto& p3 = mesh.vertices[indices[i + 1]];
            const detail::Vector3 a{p3.x - p2.x, p3.y - p2.y, p3.z - p2.z};
            const detail::Vector3 b{p1.x - p2.x, p1.y - p2.y, p1.z - p2.z};

            // Soma (P3 - P2) × (P1 - P2) antes de normalizar a face inteira
            normal[0] += a[1] * b[2] - a[2] * b[1];
            normal[1] += a[2] * b[0] - a[0] * b[2];
            normal[2] += a[0] * b[1] - a[1] * b[0];
        }

        // Cada face contribui com a sua normal unitária para os vértices do contorno
        const auto faceNormal = detail::unit(normal);
        for (const auto index : indices) {
            for (std::size_t axis = 0; axis < normal.size(); ++axis) {
                normals[index][axis] += faceNormal[axis];
            }
        }
    }

    // A função de iluminação normaliza a soma das normais de cada vértice
    std::vector<ColorRGB> colors;
    colors.reserve(mesh.vertices.size());
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        colors.push_back(calculateLighting(
            mesh.vertices[i], normals[i], viewDirection, object.material, light, ambientLight));
    }
    return colors;
}

}
