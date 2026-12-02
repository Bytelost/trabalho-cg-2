/**
 * @file
 * @brief Modelos, dimensões e posições dos objetos da corrida
 */
#include "game_scene.hpp"
#include "transformations/transformations.hpp"

#include "game_motion.hpp"

/**
 * @struct GameScene
 * @brief Instâncias do jogador, obstáculos, decorações e Sol com a fonte de luz da corrida
 */

namespace {

constexpr double floorY = -1.7;
constexpr double playerX = -4.6;
constexpr double playerHalfSize = 0.63;
constexpr double sunRadius = 0.64;

// Obstáculos verdes na pista
/**
 * @brief Posição inicial e fatores de escala de uma pirâmide da pista
 */
struct Obstacle {
    double initialX;
    double width;
    double height;
};

constexpr Obstacle obstacles[] = {
    {0.4, 1.2, 1.55},
    {4.0, 1.4, 1.85},
};

// Esferas amarelas atrás da pista
/**
 * @brief Posição horizontal, profundidade e raio de uma esfera de fundo
 */
struct Decoration {
    double x;
    double z;
    double radius;
};

constexpr Decoration decorations[] = {
    {-7.0, -4.0, 1.15},
    {-3.3, -5.2, 0.675},
    {0.5, -6.0, 1.4},
    {5.2, -4.5, 0.9},
};

/**
 * @brief Parte dos vértices locais do TXT e aplica escala, rotação e translação para o universo
 * @param[in,out] instance Instância que recebe os vértices transformados
 * @param model Modelo que fornece as coordenadas locais originais
 * @param size Fatores de escala em X, Y e Z
 * @param position Coordenadas no universo para onde a origem local é transladada
 * @param angle Rotação em graus em torno do eixo Y local
 */
void setPose(SceneObject& instance, const SceneObject& model, std::array<double, 3> size, std::array<double, 3> position, double angle = 0.0) {
    // Recupera a forma original para que os movimentos não se acumulem entre quadros
    auto& vertices = instance.mesh.vertices;
    vertices = model.mesh.vertices;

    // Gira em torno da origem local antes de posicionar a instância na cena
    geometry::scale(size[0], size[1], size[2], vertices);
    if (angle != 0.0) {
        geometry::rotateY(angle, vertices);
    }
    geometry::translate(position[0], position[1], position[2], vertices);
}

}

/**
 * @brief Instancia as malhas Winged Edge carregadas dos três TXT e monta a cena inicial
 * @pre As malhas do cubo, da pirâmide e da esfera já foram carregadas dos TXT
 * @return Cena com as oito instâncias posicionadas e a fonte de luz no instante inicial
 */
GameScene createGameScene() {
    GameScene scene{cube, {pyramid, pyramid}, {sphere, sphere, sphere, sphere}, sphere, sun};

    // Posiciona as quatro esferas fixas e aplica o material amarelo
    for (std::size_t i = 0; i < scene.decorations.size(); ++i) {
        const auto& [x, z, radius] = decorations[i];
        auto& decoration = scene.decorations[i];
        decoration.material = {{0.68, 0.47, 0.08}, {0.94, 0.70, 0.18}, {0.03, 0.03, 0.03}, 8};
        setPose(decoration, sphere, {radius, radius, radius}, {x, floorY + radius, z});
    }

    // Posiciona os objetos móveis no instante inicial
    updateGameScene(scene, 0.0, 0.0);
    return scene;
}

/**
 * @brief Atualiza os objetos móveis no universo preservando as arestas e faces de cada instância
 * @param[in,out] scene Cena persistente da corrida
 * @param elapsedSeconds Tempo transcorrido em segundos
 * @param jumpHeight Altura do salto acima da pista
 */
void updateGameScene(GameScene& scene, double elapsedSeconds, double jumpHeight) {
    // Desloca o cubo conforme a altura atual do salto
    setPose(scene.player, cube, {playerHalfSize, playerHalfSize, playerHalfSize},
            {playerX, floorY + playerHalfSize + jumpHeight, 0.0});

    // Gira cada pirâmide em seu eixo e avança em direção ao jogador
    const double angle = motion::cactusAngle(elapsedSeconds);
    for (std::size_t i = 0; i < scene.obstacles.size(); ++i) {
        const auto& obstacle = obstacles[i];
        const double x = motion::cactusX(obstacle.initialX, elapsedSeconds);
        setPose(scene.obstacles[i], pyramid, {obstacle.width, obstacle.height, obstacle.width},
                {x, floorY, 0.0}, angle);
    }

    // Mantém a esfera solar e a luz branca na mesma posição
    scene.sunlight = motion::sunlightAt(elapsedSeconds, sunRadius);
    setPose(scene.solarSphere, sphere, {sunRadius, sunRadius, sunRadius}, scene.sunlight.position);
}
