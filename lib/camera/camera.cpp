/**
 * @file
 * @brief Transformação do sistema de coordenadas do universo para o da câmera
 */

#include "camera.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace camera {
namespace {

/**
 * @brief Calcula o produto escalar entre dois vetores tridimensionais
 * @param a Primeiro vetor
 * @param b Segundo vetor
 * @return Soma dos produtos das componentes correspondentes
 */
double dot(const Vector3& a, const Vector3& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/**
 * @brief Divide as componentes de um vetor pelo seu comprimento
 * @param direction Vetor a normalizar
 * @param error Mensagem para uma direção inválida
 * @return Vetor unitário no mesmo sentido
 * @throws std::invalid_argument Se o comprimento for zero ou não finito
 */
Vector3 normalize(const Vector3& direction, const char* error) {
    const double length = std::hypot(direction[0], direction[1], direction[2]);
    if (length == 0.0 || !std::isfinite(length)) {
        throw std::invalid_argument(error);
    }

    return {direction[0] / length, direction[1] / length, direction[2] / length};
}

/**
 * @brief Calcula os eixos da câmera e monta a matriz homogênea de visão
 * @return Matriz 4 × 4 da configuração fixa no cabeçalho
 * @throws std::invalid_argument Se P coincidir com VRP ou se viewUp não definir a orientação
 */
std::array<std::array<double, 4>, 4> buildViewMatrix() {
    // Define o eixo Z da câmera do alvo P para o VRP
    const Vector3 n = normalize({VRP[0] - P[0], VRP[1] - P[1], VRP[2] - P[2]}, "P e VRP devem definir uma direção de visão válida");

    // Projeta viewUp no plano perpendicular a n para obter a direção do eixo Y
    const Vector3 up = normalize(viewUp, "viewUp deve ter uma direção válida");
    const double parallel = dot(up, n);
    const Vector3 projectedUp{
        up[0] - parallel * n[0],
        up[1] - parallel * n[1],
        up[2] - parallel * n[2],
    };

    // Rejeita vetores paralelos ao olhar considerando o arredondamento
    constexpr double tolerance = 16.0 * std::numeric_limits<double>::epsilon();
    if (dot(projectedUp, projectedUp) <= tolerance * tolerance) {
        throw std::invalid_argument("viewUp deve ter uma componente perpendicular à direção de visão");
    }
    const Vector3 v = normalize(projectedUp, "viewUp deve definir um eixo vertical válido");

    // Calcula u pelo produto vetorial v × n para completar a base da câmera
    const Vector3 u{
        v[1] * n[2] - v[2] * n[1],
        v[2] * n[0] - v[0] * n[2],
        v[0] * n[1] - v[1] * n[0],
    };

    // Monta cada linha com o eixo da câmera e o negativo do produto escalar com o VRP
    const auto cameraRow = [](const Vector3& axis) {
        return std::array<double, 4>{axis[0], axis[1], axis[2], -dot(axis, VRP)};
    };

    return {{
        cameraRow(u),
        cameraRow(v),
        cameraRow(n),
        {0.0, 0.0, 0.0, 1.0},
    }};
}

}

/**
 * @brief Transforma todos os vértices do objeto para o sistema da câmera
 * @param[in] vertices Vértices nas coordenadas absolutas do universo
 * @return Vértices em coordenadas da câmera com as mesmas arestas incidentes
 * @details Inicializa a matriz na primeira chamada e reutiliza nas seguintes
 * Os pontos à frente da câmera ficam com Z negativo
 * @throws std::invalid_argument Se a configuração fixa da câmera for inválida
 */
std::vector<geometry::Vertex> worldToCamera(const std::vector<geometry::Vertex>& vertices) {
    // Calcula os eixos e a matriz uma vez a partir de VRP, P e viewUp
    static const auto viewMatrix = buildViewMatrix();

    // Calcula as coordenadas da câmera a partir de cada ponto coluna (x, y, z, 1)
    std::vector<geometry::Vertex> cameraVertices;
    cameraVertices.reserve(vertices.size());
    for (const auto& vertex : vertices) {
        const auto transformCoordinate = [&vertex](const std::array<double, 4>& row) {
            return row[0] * vertex.x + row[1] * vertex.y + row[2] * vertex.z + row[3];
        };

        // Guarda XYZ e a aresta incidente no resultado da chamada
        // A última linha da matriz mantém w igual a 1
        cameraVertices.push_back({
            transformCoordinate(viewMatrix[0]),
            transformCoordinate(viewMatrix[1]),
            transformCoordinate(viewMatrix[2]),
            vertex.incidentEdge,
        });
    }

    return cameraVertices;
}

}
