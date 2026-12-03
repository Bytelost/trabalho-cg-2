/**
 * @file
 * @brief Cálculo dos eixos da câmera na convenção de Alvy Ray Smith
 * @details VRP, P e viewUp descrevem a câmera no universo
 * A projeção ortográfica usa Z positivo para a frente e um observador comum na direção oposta
 */

#include "camera.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

/**
 * @struct camera::CameraBasis
 * @brief Eixos unitários horizontal, vertical e de observação expressos no universo
 */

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
    // Obtém o comprimento e verifica se a divisão define uma direção unitária
    const double length = std::hypot(direction[0], direction[1], direction[2]);
    if (length == 0.0 || !std::isfinite(length)) {
        throw std::invalid_argument(error);
    }

    return {direction[0] / length, direction[1] / length, direction[2] / length};
}

/**
 * @brief Calcula os eixos da câmera a partir da configuração fixa
 * @return Base ortonormal com +Z no sentido do olhar
 * @throws std::invalid_argument Se P coincidir com VRP ou se viewUp não definir a orientação
 */
CameraBasis buildCameraBasis() {
    // Define o eixo Z da câmera do VRP para o alvo P
    const Vector3 n = normalize({P[0] - VRP[0], P[1] - VRP[1], P[2] - VRP[2]}, "P e VRP devem definir uma direção de visão válida");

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

    // Calcula u pelo produto vetorial n × v para completar a base da câmera
    const Vector3 u{
        n[1] * v[2] - n[2] * v[1],
        n[2] * v[0] - n[0] * v[2],
        n[0] * v[1] - n[1] * v[0],
    };

    return {u, v, n};
}

}

/**
 * @brief Fornece os eixos unitários da câmera na convenção de Alvy Ray Smith
 * @return Referência à base fixa com X em u, Y em v e Z em n
 * @details A base é inicializada na primeira chamada e reutilizada nas seguintes
 * @throws std::invalid_argument Se a configuração fixa da câmera for inválida
 */
const CameraBasis& getCameraBasis() {
    // Calcula os eixos uma vez a partir de VRP, P e viewUp
    static const CameraBasis basis = buildCameraBasis();
    return basis;
}

}
