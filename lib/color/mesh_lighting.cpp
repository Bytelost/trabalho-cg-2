/**
 * @file
 * @brief Iluminação dos vértices de uma malha winged-edge
 */

#include "color.hpp"
#include "lighting_terms.hpp"

namespace color {

/**
 * @brief Calcula a cor de cada vértice original com a média das normais incidentes
 * @param object Malha e material do objeto
 * @param light Fonte pontual da cena
 * @param ambientLight Intensidade ambiente em RGB
 * @param viewDirection Direção para o observador
 * @return Cores na ordem dos vértices da malha
 */
std::vector<ColorRGB> calculateVertexColors(
    const SceneObject& object, const PointLight& light, const ColorRGB& ambientLight,
    const std::array<double, 3>& viewDirection) {
    const auto& mesh = object.mesh;
    std::vector<detail::Vector3> normals(mesh.vertices.size());
    for (geometry::Index face = 0; face < mesh.faces.size(); ++face) {
        const auto indices = geometry::faceVertexIndices(mesh, face);
        detail::Vector3 normal{};

        // Soma os produtos vetoriais do contorno para obter a normal orientada da face
        for (std::size_t i = 0; i < indices.size(); ++i) {
            const auto& a = mesh.vertices[indices[i]];
            const auto& b = mesh.vertices[indices[(i + 1) % indices.size()]];
            normal[0] += (a.y - b.y) * (a.z + b.z);
            normal[1] += (a.z - b.z) * (a.x + b.x);
            normal[2] += (a.x - b.x) * (a.y + b.y);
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
