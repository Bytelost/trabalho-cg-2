/**
 * @file
 * @brief Recorte de polígonos pelo algoritmo de Sutherland–Hodgman
 */

#include "cut.hpp"
#include "pipeline/pipeline.hpp"

#include <utility>

namespace cut {
namespace {

struct ClipPlane {
    std::size_t axis;
    double limit;
    bool lower;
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
        const bool crossing = (previousDistance < 0.0 && currentDistance > 0.0)
                           || (previousDistance > 0.0 && currentDistance < 0.0);

        // Usa o mesmo fator de interseção na tela e no universo
        if (crossing) {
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
 * @return Contornos recortados com posições prontas para iluminação e desenho
 */
std::vector<ClippedFace> clipMesh(const geometry::WingedEdgeMesh& mesh) {
    // Projeta cada vértice compartilhado uma vez
    const auto projected = pipeline::worldToScreen(mesh.vertices);
    std::vector<ClippedFace> result;
    for (geometry::Index face = 0; face < mesh.faces.size(); ++face) {
        // Recupera o contorno seguindo as arestas do lado que pertence à face
        std::vector<ClippedVertex> polygon;
        const auto first = mesh.faces[face].incidentEdge;
        auto current = first;
        do {
            const auto& edge = mesh.edges[current];
            const bool followsEdge = edge.left.face == face;
            const auto vertex = followsEdge ? edge.start : edge.end;
            const auto& screen = projected[vertex];
            polygon.push_back({mesh.vertices[vertex], {screen.x, screen.y, screen.z}});
            current = followsEdge ? edge.left.next : edge.right.next;
        } while (current != first);

        // Descarta o contorno quando restam menos de três vértices
        for (const auto& plane : planes) {
            polygon = clipAgainstPlane(polygon, plane);
            if (polygon.size() < 3) {
                break;
            }
        }
        if (polygon.size() >= 3) {
            result.push_back({face, std::move(polygon)});
        }
    }
    return result;
}

}
