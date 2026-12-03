/**
 * @file
 * @brief Movimento dos obstáculos, do Sol e do personagem
 * @details O relógio da corrida é comum às animações e cada pose é avaliada em segundos
 * Espaço aciona o salto e os obstáculos circulam enquanto o servidor atende a pedidos de quadro
 */
#include "game_motion.hpp"

#include "transformations/transformations.hpp"

#include <cmath>

namespace {

constexpr double sunCycleSeconds = 20.0;
constexpr double cactusTurnSeconds = 6.0;
constexpr double jumpDuration = 1.0;
constexpr double jumpPeak = 2.6; // Altura adicional no meio do salto em unidades do universo

}

namespace motion {

/**
 * @brief Gira o cacto no sentido anti-horário em torno de Z e percorre a pista no eixo X do universo
 * @param[in,out] cactus Esfera com os vértices em repouso e o pivô inicial
 * @param elapsedSeconds Segundos desde o início da animação
 */
void cactusMovement(MovingObject& cactus, double elapsedSeconds) {
    constexpr double speed = 2.5; // Unidades do universo por segundo
    constexpr double right = 10.0;
    constexpr double trackLength = 20.0;

    // Calcula a posição na pista e a rotação no instante do quadro
    const auto& [x, y, z] = cactus.initialPosition;
    const double trackX = right - std::fmod(right - x + speed * elapsedSeconds, trackLength);
    const double angle = 360.0 * std::fmod(elapsedSeconds, cactusTurnSeconds) / cactusTurnSeconds;

    // Leva o pivô à origem, gira a esfera e a posiciona no novo ponto da pista
    auto& vertices = cactus.object.mesh.vertices;
    vertices = cactus.restVertices;
    geometry::translate(-x, -y, -z, vertices);
    geometry::rotateZ(angle, vertices);
    geometry::translate(trackX, y, z, vertices);
}

/**
 * @brief Move o Sol ao longo de X da borda direita até a esquerda e reinicia o ciclo
 * @param[in,out] sun Esfera visível e fonte pontual que compartilham o deslocamento do quadro
 * @param elapsedSeconds Segundos desde o início da animação
 */
void sunMovement(EmissiveObject& sun, double elapsedSeconds) {
    // Calcula o deslocamento a partir do centro inicial do Sol no universo
    const auto& [x, y, z] = sun.body.initialPosition;
    // A fase percorre o intervalo de zero até um e volta a zero na virada do ciclo
    const double phase = std::fmod(elapsedSeconds, sunCycleSeconds) / sunCycleSeconds;
    const double dx = (sun.endX - x) * phase;

    // Translada os vértices da esfera e coloca a fonte no novo centro em coordenadas do universo
    auto& vertices = sun.body.object.mesh.vertices;
    vertices = sun.body.restVertices;
    geometry::translate(dx, 0.0, 0.0, vertices);
    sun.light.position = {x + dx, y, z};
}

/**
 * @brief Aplica os movimentos do quadro antes da projeção
 * @param[in,out] scene Instâncias posicionadas no universo e fonte de luz da corrida
 * @param elapsedSeconds Segundos desde o início da animação
 * @param jump Estado do salto acionado pelo jogador
 */
void updateGameScene(GameScene& scene, double elapsedSeconds, const PlayerJump& jump) {
    // Parte da pose de repouso para aplicar a altura absoluta do salto
    auto& vertices = scene.player.object.mesh.vertices;
    vertices = scene.player.restVertices;
    jump.playerMovement(elapsedSeconds, vertices);

    // Atualiza os obstáculos e a luz no mesmo instante do jogo
    for (auto& cactus : scene.obstacles) {
        cactusMovement(cactus, elapsedSeconds);
    }
    sunMovement(scene.sun, elapsedSeconds);
}

}

/**
 * @brief Inicia um salto quando o anterior já terminou
 * @param now Instante do comando em segundos no relógio da animação
 */
void PlayerJump::start(double now) {
    // Aceita o comando quando o jogador está no chão
    if (!startedAt || now - *startedAt >= jumpDuration) {
        startedAt = now;
    }
}

/**
 * @brief Translada o cubo no eixo Y do universo conforme a fase do salto
 * @param now Instante de amostragem em segundos no mesmo relógio usado por start
 * @param[in,out] vertices Vértices na posição de repouso no universo que recebem a translação do quadro
 */
void PlayerJump::playerMovement(double now, std::vector<geometry::Vertex>& vertices) const {
    // Mantém a posição de repouso fora do intervalo do salto
    if (!startedAt || now <= *startedAt || now >= *startedAt + jumpDuration) return;

    // Converte o tempo em uma fase entre zero e um para avaliar a parábola
    const double phase = (now - *startedAt) / jumpDuration;
    const double height = 4.0 * jumpPeak * phase * (1.0 - phase);

    // Aplica a matriz de translação aos vértices antes da projeção
    geometry::translate(0.0, height, 0.0, vertices);
}
