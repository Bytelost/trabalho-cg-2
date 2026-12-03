/**
 * @file
 * @brief Transformações geométricas 3D em coordenadas homogêneas
 */

#include "transformations.hpp"

#include <array>
#include <cmath>
#include <cstddef>

namespace geometry {
namespace {

using Matrix4x4 = std::array<std::array<double, 4>, 4>;
// Uma linha por componente homogênea e uma coluna por vértice da malha
using PointMatrix = std::array<std::vector<double>, 4>;

constexpr double radiansPerDegree = 3.14159265358979323846 / 180.0;

/**
 * @brief Multiplica a matriz de transformação 4 × 4 pela matriz de pontos 4 × N
 * @param transformation Matriz homogênea de escala, rotação ou translação
 * @param[in,out] vertices Vértices com as coordenadas no universo
 */
void applyTransformation(const Matrix4x4& transformation, std::vector<Vertex>& vertices) {
    // Monta a matriz de pontos com uma coluna homogênea por vértice
    PointMatrix points;
    for (const auto& vertex : vertices) {
        points[0].push_back(vertex.x);
        points[1].push_back(vertex.y);
        points[2].push_back(vertex.z);
        points[3].push_back(1.0);
    }

    for (std::size_t column = 0; column < vertices.size(); ++column) {
        // Calcula uma coluna do produto usando as quatro linhas da transformação
        std::array<double, 4> result{};
        for (std::size_t row = 0; row < result.size(); ++row) {
            for (std::size_t factor = 0; factor < result.size(); ++factor) {
                result[row] += transformation[row][factor] * points[factor][column];
            }
        }

        // Atualiza as coordenadas e preserva a aresta incidente do vértice
        // A última linha de cada transformação mantém w igual a 1
        auto& vertex = vertices[column];
        vertex.x = result[0];
        vertex.y = result[1];
        vertex.z = result[2];
    }
}

}

/**
 * @brief Desloca todos os vértices nos três eixos
 * @param dx Deslocamento no eixo X
 * @param dy Deslocamento no eixo Y
 * @param dz Deslocamento no eixo Z
 * @param[in,out] vertices Vértices a transladar
 */
void translate(double dx, double dy, double dz, std::vector<Vertex>& vertices) {
    // Coloca os deslocamentos na última coluna da matriz homogênea
    const Matrix4x4 transformation{{
        {1, 0, 0, dx},
        {0, 1, 0, dy},
        {0, 0, 1, dz},
        {0, 0, 0, 1},
    }};

    applyTransformation(transformation, vertices);
}

/**
 * @brief Escala o objeto nos três eixos em relação à origem
 * @param sx Fator no eixo X
 * @param sy Fator no eixo Y
 * @param sz Fator no eixo Z
 * @param[in,out] vertices Vértices do objeto
 */
void scale(double sx, double sy, double sz, std::vector<Vertex>& vertices) {
    // Multiplica cada coordenada pelo fator da diagonal e conserva w igual a um
    const Matrix4x4 transformation{{
        {sx, 0, 0, 0},
        {0, sy, 0, 0},
        {0, 0, sz, 0},
        {0, 0, 0, 1},
    }};

    applyTransformation(transformation, vertices);
}

/**
 * @brief Gira os vértices em torno do eixo X do universo
 * @param degrees Ângulo em graus pela regra da mão direita
 * @param[in,out] vertices Vértices a girar
 */
void rotateX(double degrees, std::vector<Vertex>& vertices) {
    // Converte o ângulo para radianos antes de calcular seno e cosseno
    const double radians = degrees * radiansPerDegree;
    const double cosine = std::cos(radians);
    const double sine = std::sin(radians);

    // Mantém X e gira as coordenadas no plano YZ
    const Matrix4x4 transformation{{
        {1, 0, 0, 0},
        {0, cosine, -sine, 0},
        {0, sine, cosine, 0},
        {0, 0, 0, 1},
    }};

    applyTransformation(transformation, vertices);
}

/**
 * @brief Gira os vértices em torno do eixo Y do universo
 * @param degrees Ângulo em graus pela regra da mão direita
 * @param[in,out] vertices Vértices a girar
 */
void rotateY(double degrees, std::vector<Vertex>& vertices) {
    // Converte o ângulo para radianos antes de calcular seno e cosseno
    const double radians = degrees * radiansPerDegree;
    const double cosine = std::cos(radians);
    const double sine = std::sin(radians);

    // Mantém Y e gira as coordenadas no plano XZ
    const Matrix4x4 transformation{{
        {cosine, 0, sine, 0},
        {0, 1, 0, 0},
        {-sine, 0, cosine, 0},
        {0, 0, 0, 1},
    }};

    applyTransformation(transformation, vertices);
}

/**
 * @brief Gira os vértices em torno do eixo Z do universo
 * @param degrees Ângulo em graus pela regra da mão direita
 * @param[in,out] vertices Vértices a girar
 */
void rotateZ(double degrees, std::vector<Vertex>& vertices) {
    // Converte o ângulo para radianos antes de calcular seno e cosseno
    const double radians = degrees * radiansPerDegree;
    const double cosine = std::cos(radians);
    const double sine = std::sin(radians);

    // Mantém Z e gira as coordenadas no plano XY
    const Matrix4x4 transformation{{
        {cosine, -sine, 0, 0},
        {sine, cosine, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1},
    }};

    applyTransformation(transformation, vertices);
}

}
