/**
 * @file
 * @brief Movimento dos obstáculos, do Sol e do personagem
 */
#include "game_motion.hpp"

#include "camera/camera.hpp"
#include "pipeline/pipeline.hpp"

#include <algorithm>
#include <cmath>

/**
 * @struct PlayerJump
 * @brief Guarda o instante de início para calcular a altura do salto em cada quadro
 */

namespace {

constexpr double sunCycleSeconds = 20.0;
constexpr double pyramidTurnSeconds = 6.0;
constexpr double jumpDuration = 1.0;
constexpr double jumpPeak = 2.6;

}

namespace motion {

/**
 * @brief Move o cacto para a esquerda e repõe sua posição além da borda direita
 * @param initialX Posição inicial do obstáculo em X no universo
 * @param elapsedSeconds Segundos desde o início da animação
 * @return Coordenada X ao longo da pista após aplicar o movimento cíclico
 */
double cactusX(double initialX, double elapsedSeconds) {
    constexpr double speed = 2.5;
    constexpr double right = 10.0;
    constexpr double trackLength = 20.0;
    // Reduz a distância percorrida a uma volta da pista
    return right - std::fmod(right - initialX + speed * elapsedSeconds, trackLength);
}

/**
 * @brief Calcula o ângulo dos obstáculos em graus no instante do quadro
 * @param elapsedSeconds Segundos desde o início da animação
 * @return Ângulo em graus para a rotação em torno do eixo Y, com uma volta no sentido negativo a cada seis segundos
 */
double cactusAngle(double elapsedSeconds) {
    return -360.0 * std::fmod(elapsedSeconds, pyramidTurnSeconds) / pyramidTurnSeconds;
}

/**
 * @brief Posiciona a fonte branca na trajetória horizontal do Sol
 * @param sunRadius Raio da esfera solar
 * @param elapsedSeconds Tempo transcorrido desde o início da animação
 * @return Fonte com a posição atual no universo e a intensidade RGB da luz original
 */
PointLight sunlightAt(double elapsedSeconds, double sunRadius) {
    // Calcula a coordenada horizontal da fonte no referencial da câmera
    const auto& u = camera::getCameraBasis().u;
    double initialX = 0.0;
    for (std::size_t axis = 0; axis < u.size(); ++axis) {
        initialX += (sun.position[axis] - camera::VRP[axis]) * u[axis];
    }

    // Percorre a janela da direita para a esquerda e reinicia a cada ciclo
    const double phase = std::fmod(elapsedSeconds, sunCycleSeconds) / sunCycleSeconds;
    const double start = pipeline::right - sunRadius;
    const double end = pipeline::left + sunRadius;
    const double offset = start + (end - start) * phase - initialX;
    PointLight light = sun;
    for (std::size_t axis = 0; axis < u.size(); ++axis) {
        light.position[axis] += offset * u[axis];
    }
    return light;
}

}

/**
 * @brief Inicia um salto quando o anterior já terminou
 * @param now Instante do comando em segundos no relógio da animação
 */
void PlayerJump::start(double now) {
    if (!startedAt || now - *startedAt >= jumpDuration) {
        startedAt = now;
    }
}

/**
 * @brief Calcula a altura acima da pista pela trajetória parabólica
 * @param now Instante de amostragem em segundos no mesmo relógio usado por start
 * @return Deslocamento vertical em unidades do universo, igual a zero antes e depois do salto
 */
double PlayerJump::height(double now) const {
    if (!startedAt) return 0.0;
    // Converte o tempo em uma fase entre zero e um para avaliar a parábola
    const double phase = std::clamp((now - *startedAt) / jumpDuration, 0.0, 1.0);
    return 4.0 * jumpPeak * phase * (1.0 - phase);
}
