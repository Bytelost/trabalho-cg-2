/**
 * @file
 * @brief Pipeline ortográfico de Alvy Ray Smith com +Z na direção do olhar
 * @details Nesta implementação cada ponto é uma coluna e a matriz da direita atua primeiro
 * A composição termina em XY contínuo para preservar os atributos nas interseções
 * O FillPoly converte os limites em pixels durante a varredura
 * No memo view84 a passagem final para pixels inclui M de meio pixel seguida de floor
 */

#include "pipeline.hpp"

#include "camera/camera.hpp"

#include <array>
#include <cstddef>

namespace pipeline {
namespace {

using Matrix = std::array<std::array<double, 4>, 4>;

// Rejeita na compilação volumes degenerados e dimensões que impediriam a normalização
static_assert(left < right && bottom < top, "A janela ortográfica deve ter área positiva");
static_assert(0 < near && near < far, "As distâncias de recorte devem ser positivas e crescentes");
static_assert(viewportWidth > 0 && viewportHeight > 0, "A região de desenho deve ter área positiva");

/**
 * @brief Monta A para levar o VRP à origem
 * @return Matriz de translação pelo negativo da posição da câmera
 */
Matrix makeA() {
    // A última coluna subtrai a posição da câmera de cada ponto do universo
    const auto& [x, y, z] = camera::VRP;
    return {{
        {1, 0, 0, -x},
        {0, 1, 0, -y},
        {0, 0, 1, -z},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Monta B para expressar os pontos nos eixos da câmera
 * @return Matriz com os eixos u, v e n nas linhas
 */
Matrix makeB() {
    // Cada linha projeta o ponto deslocado em um dos eixos unitários da câmera
    const auto& [u, v, n] = camera::getCameraBasis();
    return {{
        {u[0], u[1], u[2], 0},
        {v[0], v[1], v[2], 0},
        {n[0], n[1], n[2], 0},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Monta a translação ortográfica T0
 * @return Matriz que centraliza a janela em XY e leva o plano próximo a Z zero
 */
Matrix makeOrthographicTranslation() {
    // Calcula o centro da janela no plano XY da câmera
    const double centerX = (left + right) / 2.0;
    const double centerY = (bottom + top) / 2.0;

    return {{
        {1, 0, 0, -centerX},
        {0, 1, 0, -centerY},
        {0, 0, 1, -near},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Monta a escala ortográfica S0
 * @return Matriz que normaliza X e Y para [-1, 1] e Z para [0, 1]
 */
Matrix makeOrthographicScale() {
    // Usa a metade das dimensões em XY e o intervalo inteiro em Z
    const double halfWidth = (right - left) / 2.0;
    const double halfHeight = (top - bottom) / 2.0;

    return {{
        {1.0 / halfWidth, 0, 0, 0},
        {0, 1.0 / halfHeight, 0, 0},
        {0, 0, 1.0 / (far - near), 0},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Monta J para orientar Y para baixo na região de desenho
 * @return Matriz que troca o sinal de Y
 */
Matrix makeJ() {
    // O eixo vertical da tela cresce para baixo
    return {{
        {1, 0, 0, 0},
        {0, -1, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Monta K para converter X e Y ao intervalo [0, 1]
 * @return Matriz que divide X e Y por dois e soma meio a cada eixo
 */
Matrix makeK() {
    // Mapeia os extremos normalizados de XY para zero e um
    return {{
        {0.5, 0, 0, 0.5},
        {0, 0.5, 0, 0.5},
        {0, 0, 1, 0},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Monta L para levar X e Y ao retângulo de desenho
 * @return Matriz com as dimensões e a origem do viewport
 */
Matrix makeL() {
    // Escala XY pelo tamanho em pixels e soma a origem da viewport
    return {{
        {viewportWidth, 0, 0, viewportX},
        {0, viewportHeight, 0, viewportY},
        {0, 0, 1, 0},
        {0, 0, 0, 1},
    }};
}

/**
 * @brief Multiplica duas matrizes 4 × 4
 * @param leftMatrix Matriz à esquerda no produto
 * @param rightMatrix Matriz à direita no produto
 * @return Produto das matrizes na ordem recebida
 */
Matrix multiply(const Matrix& leftMatrix, const Matrix& rightMatrix) {
    // Combina cada linha da primeira matriz com cada coluna da segunda
    Matrix result{};
    for (std::size_t row = 0; row < result.size(); ++row) {
        for (std::size_t column = 0; column < result[row].size(); ++column) {
            for (std::size_t factor = 0; factor < result.size(); ++factor) {
                result[row][column] += leftMatrix[row][factor] * rightMatrix[factor][column];
            }
        }
    }
    return result;
}

/**
 * @brief Concatena as sete matrizes do universo até a tela
 * @return Matriz que age sobre pontos coluna da direita para a esquerda
 */
Matrix makeWorldToScreenMatrix() {
    // Compõe a câmera, a normalização ortográfica e o mapeamento para a tela
    const Matrix view = multiply(makeB(), makeA());
    const Matrix orthographic = multiply(makeOrthographicScale(), makeOrthographicTranslation());
    const Matrix viewport = multiply(makeL(), multiply(makeK(), makeJ()));

    // Com pontos coluna a matriz mais à direita atua primeiro
    return multiply(viewport, multiply(orthographic, view));
}

}

/**
 * @brief Converte os vértices do universo para coordenadas contínuas de tela
 * @param[in] vertices Vértices do objeto em coordenadas absolutas
 * @return Vértices com XY em pixels, Z próximo em zero e Z distante em um
 * @details A matriz é montada na primeira chamada e reutilizada nas seguintes
 * @details Pontos externos são mapeados além dos limites da região ou da profundidade
 */
std::vector<geometry::Vertex> worldToScreen(const std::vector<geometry::Vertex>& vertices) {
    // Calcula L · K · J · Sₒ · Tₒ · B · A uma vez
    static const Matrix matrix = makeWorldToScreenMatrix();

    // Multiplica cada ponto coluna homogêneo e preserva sua aresta incidente
    std::vector<geometry::Vertex> result;
    result.reserve(vertices.size());
    for (const auto& vertex : vertices) {
        // A última parcela corresponde à coordenada homogênea w igual a um
        const auto coordinate = [&vertex](const std::array<double, 4>& row) {
            return row[0] * vertex.x + row[1] * vertex.y + row[2] * vertex.z + row[3];
        };

        result.push_back({
            coordinate(matrix[0]),
            coordinate(matrix[1]),
            coordinate(matrix[2]),
            vertex.incidentEdge,
        });
    }
    return result;
}

}
