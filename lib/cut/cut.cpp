/**
 * @file
 * @brief Recorte de polígonos pelo algoritmo de Sutherland–Hodgman
 * @details A seção 6.12.5 descreve o recorte sucessivo contra cada borda
 * Aqui o volume inclui também os planos próximo e distante e o mapeamento ortográfico
 * permite interpolar posição no universo, profundidade e cor com o mesmo fator t
 */

#include "cut.hpp"
#include "pipeline/pipeline.hpp"

#include <stdexcept>
#include <utility>

/**
 * @struct cut::ClippedVertex
 * @brief Posição no universo, posição projetada com profundidade e cor de um vértice do recorte
 */

/**
 * @struct cut::ClippedFace
 * @brief Índice da face de origem e contorno resultante do recorte
 */

namespace cut {
namespace {

/**
 * @brief Eixo e limite de corte com indicação do lado interno do volume
 */
struct ClipPlane {
    std::size_t axis; // Coordenada testada com X em 0, Y em 1 e Z em 2
    double limit;
    bool lower; // Verdadeiro quando o interior fica acima do limite mínimo
};

// Os quatro limites do viewport e os dois limites de profundidade
constexpr std::array<ClipPlane, 6> planes{{
    {0, pipeline::viewportX, true},
    {0, pipeline::viewportX + pipeline::viewportWidth, false},
    {1, pipeline::viewportY, true},
    {1, pipeline::viewportY + pipeline::viewportHeight, false},
    {2, 0.0, true},
    {2, 1.0, false},
}};

/**
 * @brief Recorta o contorno em relação a um plano
 * @param polygon Vértices na ordem do contorno
 * @param plane Limite do volume a aplicar nesta passagem
 * @return Contorno com os vértices internos e as interseções
 */
std::vector<ClippedVertex> clipAgainstPlane(
    const std::vector<ClippedVertex>& polygon, const ClipPlane& plane) {
    // Valores positivos ficam dentro do volume e zero fica sobre a borda
    const auto signedDistance = [&plane](const ClippedVertex& vertex) {
        const double offset = vertex.screen[plane.axis] - plane.limit;
        return plane.lower ? offset : -offset;
    };

    // Começa pelo último vértice para incluir o segmento que fecha a face
    std::vector<ClippedVertex> output;
    const ClippedVertex* previous = &polygon.back();
    double previousDistance = signedDistance(*previous);
    for (const ClippedVertex& current : polygon) {
        const double currentDistance = signedDistance(current);
        // Extremos estritamente em lados opostos geram uma nova interseção
        const bool crossing = (previousDistance < 0.0 && currentDistance > 0.0)
                           || (previousDistance > 0.0 && currentDistance < 0.0);

        // Usa o mesmo fator de interseção na tela e no universo
        if (crossing) {
            // A distância ao plano varia linearmente ao longo da aresta na projeção ortográfica
            const double t = previousDistance / (previousDistance - currentDistance);
            const auto interpolate = [t](double start, double end) {
                return start + t * (end - start);
            };
            ClippedVertex intersection{
                {
                    interpolate(previous->world.x, current.world.x),
                    interpolate(previous->world.y, current.world.y),
                    interpolate(previous->world.z, current.world.z),
                },
                {
                    interpolate(previous->screen[0], current.screen[0]),
                    interpolate(previous->screen[1], current.screen[1]),
                    interpolate(previous->screen[2], current.screen[2]),
                },
                {
                    interpolate(previous->color.red, current.color.red),
                    interpolate(previous->color.green, current.color.green),
                    interpolate(previous->color.blue, current.color.blue),
                },
            };

            // Mantém a interseção exatamente sobre o plano de corte
            intersection.screen[plane.axis] = plane.limit;
            output.push_back(intersection);
        }

        // Preserva os vértices internos e os que já estão sobre a borda
        if (currentDistance >= 0.0) {
            output.push_back(current);
        }
        previous = &current;
        previousDistance = currentDistance;
    }
    return output;
}

}

/**
 * @brief Projeta os vértices e recorta cada face da malha
 * @param mesh Malha com os vértices em coordenadas absolutas do universo
 * @param colors Cores por vértice na ordem da malha ou vetor vazio para recorte geométrico
 * @return Contornos recortados com posições e cores interpoladas nas interseções
 * @throws std::invalid_argument Se um vetor de cores preenchido tiver tamanho diferente do número de vértices
 */
std::vector<ClippedFace> clipMesh(const geometry::WingedEdgeMesh& mesh,
                                  const std::vector<ColorRGB>& colors) {
    if (!colors.empty() && colors.size() != mesh.vertices.size()) {
        throw std::invalid_argument("A malha deve ter uma cor por vértice");
    }

    // Projeta cada vértice compartilhado uma vez
    const auto projected = pipeline::worldToScreen(mesh.vertices);
    std::vector<ClippedFace> result;
    for (geometry::Index face = 0; face < mesh.faces.size(); ++face) {
        // Reúne as posições e as cores do contorno original
        std::vector<ClippedVertex> polygon;
        for (const auto vertex : geometry::faceVertexIndices(mesh, face)) {
            const auto& screen = projected[vertex];
            const ColorRGB color = colors.empty() ? ColorRGB{} : colors[vertex];
            polygon.push_back({mesh.vertices[vertex], {screen.x, screen.y, screen.z}, color});
        }

        // Descarta o contorno quando restam menos de três vértices
        for (const auto& plane : planes) {
            polygon = clipAgainstPlane(polygon, plane);
            if (polygon.size() < 3) {
                break;
            }
        }
        // Só um contorno com pelo menos três pontos pode alimentar o preenchimento
        if (polygon.size() >= 3) {
            result.push_back({face, std::move(polygon)});
        }
    }
    return result;
}

}
