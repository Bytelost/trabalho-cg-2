#pragma once

#include "game_scene.hpp"

#include <optional>

/**
 * @struct PlayerJump
 * @brief Guarda o instante de início para calcular a altura do salto em cada quadro
 */
struct PlayerJump {
    // Registra o comando no relógio monotônico da corrida
    void start(double now);
    // Aplica o salto aos vértices já posicionados no chão
    void playerMovement(double now, std::vector<geometry::Vertex>& vertices) const;

private:
    std::optional<double> startedAt; // Instante do último salto em segundos no relógio do servidor
};

namespace motion {

void cactusMovement(MovingObject& cactus, double elapsedSeconds);
void sunMovement(EmissiveObject& sun, double elapsedSeconds);
// Avalia as poses dos objetos no mesmo instante em segundos
void updateGameScene(GameScene& scene, double elapsedSeconds, const PlayerJump& jump);

}
