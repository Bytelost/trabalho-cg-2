/**
 * @file
 * @brief Montagem e posicionamento dos modelos da corrida no universo
 * @details O material pertence ao papel da instância e as coordenadas iniciais vêm dos TXT
 * floorY define a altura de apoio dos modelos e o fundo visual é pintado pelo renderizador
 */
#include "game_scene.hpp"

#include "camera/camera.hpp"
#include "pipeline/pipeline.hpp"
#include "transformations/transformations.hpp"

#include <algorithm>
#include <utility>

namespace {

constexpr double floorY = -1.7; // Altura de apoio usada para posicionar as malhas
constexpr double playerX = -4.6;
constexpr double playerHalfSize = 0.63; // Semiaresta do cubo depois da escala
constexpr double sunRadius = 0.64;

/**
 * @brief Define a posição inicial em X e o raio de um cacto
 */
struct CactusLayout {
    double initialX;
    double radius;
};

constexpr CactusLayout cacti[] = {{0.4, 0.775}, {4.0, 0.925}};

/**
 * @brief Prepara uma cópia da malha do TXT para movimentos sucessivos
 * @param model Cópia do objeto base com sua geometria e seu material
 * @param size Fatores de escala nos eixos X, Y e Z
 * @param position Posição inicial do pivô no universo
 * @return Instância posicionada e cópia de seus vértices em repouso
 */
MovingObject createMovingObject(SceneObject model, std::array<double, 3> size, std::array<double, 3> position) {
    // Ajusta o tamanho e leva o modelo à posição inicial no universo
    auto& vertices = model.mesh.vertices;
    geometry::scale(size[0], size[1], size[2], vertices);
    geometry::translate(position[0], position[1], position[2], vertices);

    // Guarda a pose de partida para calcular cada quadro de forma independente
    auto restVertices = vertices;
    return {std::move(model), std::move(restVertices), position};
}

/**
 * @brief Cria o jogador a partir do cubo vermelho
 * @return Cubo com escala uniforme e material do jogador
 */
MovingObject createPlayer() {
    return createMovingObject({cube, playerMaterial}, {playerHalfSize, playerHalfSize, playerHalfSize}, {playerX, floorY + playerHalfSize, 0.0});
}

/**
 * @brief Cria um cacto a partir da esfera facetada do TXT
 * @param layout Posição inicial em X e raio do obstáculo
 * @return Esfera verde apoiada na pista com o pivô no centro
 */
MovingObject createCactus(const CactusLayout& layout) {
    // O centro fica um raio acima do chão para apoiar a esfera na posição de repouso
    const auto [x, radius] = layout;
    return createMovingObject({sphere, cactusMaterial}, {radius, radius, radius}, {x, floorY + radius, 0.0});
}

/**
 * @brief Cria uma pirâmide amarela fixa no fundo da pista
 * @param x Posição horizontal do centro no universo
 * @param z Profundidade do centro no universo
 * @param size Fator de escala uniforme da pirâmide
 * @return Decoração com material, tamanho e posição finais
 */
SceneObject createDecoration(double x, double z, double size) {
    // Copia a pirâmide do TXT e define a reflexão da superfície amarela
    SceneObject decoration{pyramid, decorationMaterial};

    // Posiciona a base da pirâmide sobre o chão depois da escala
    auto& vertices = decoration.mesh.vertices;
    geometry::scale(size, size, size, vertices);
    geometry::translate(x, floorY, z, vertices);
    return decoration;
}

/**
 * @brief Cria a esfera que representa o Sol com emissão de luz branca
 * @return Objeto emissor com malha esférica amarela e intensidade branca para iluminar a cena
 */
EmissiveObject createSun() {
    constexpr double y = 3.55;
    constexpr double z = 0.5;

    // Mede os extremos da esfera facetada na horizontal da janela ortográfica
    const auto& u = camera::getCameraBasis().u;
    const auto horizontalOffset = [&](const geometry::Vertex& v) {
        return sunRadius * (u[0] * v.x + u[1] * v.y + u[2] * v.z);
    };
    const auto& vertices = sphere.vertices;
    const auto [leftmost, rightmost] = std::minmax_element(vertices.begin(), vertices.end(),
        [&](const auto& a, const auto& b) { return horizontalOffset(a) < horizontalOffset(b); });

    // Resolve a posição X do centro no universo para cada borda mantendo Y e Z fixos
    const auto& eye = camera::VRP;
    const double offset = u[1] * (y - eye[1]) + u[2] * (z - eye[2]);
    // Como a câmera é fixa e u possui componente X, a equação horizontal tem solução em X
    const double startX = eye[0] + (pipeline::right - horizontalOffset(*rightmost) - offset) / u[0];
    const double endX = eye[0] + (pipeline::left - horizontalOffset(*leftmost) - offset) / u[0];

    // O mesmo centro posiciona a esfera amarela e a fonte branca na partida
    // Os coeficientes escolhidos suavizam a queda da intensidade ao longo da pista
    const PointLight sunlight{{startX, y, z}, {1.0, 1.0, 1.0}, {1.0, 0.02, 0.001}};
    return {createMovingObject({sphere, sunMaterial}, {sunRadius, sunRadius, sunRadius}, sunlight.position),
            sunlight, endX};
}


}

/**
 * @brief Monta a corrida com oito instâncias dos três modelos carregados dos TXT
 * @pre As malhas do cubo, da pirâmide e da esfera já foram carregadas
 * @return Cena posicionada no instante inicial com o jogador no chão
 */
GameScene createGameScene() {
    // Monta o jogador, os obstáculos, as decorações e o Sol a partir dos modelos
    return {
        createPlayer(),
        {createCactus(cacti[0]), createCactus(cacti[1])},
        {createDecoration(-7.0, -4.0, 2.3), createDecoration(-3.3, -5.2, 1.35),
         createDecoration(0.5, -6.0, 2.8), createDecoration(5.2, -4.5, 1.8)},
        createSun()
    };
}
