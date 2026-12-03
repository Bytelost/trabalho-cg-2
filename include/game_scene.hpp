#pragma once

#include "fillpoly/fillpoly.hpp"
#include "object.hpp"

/**
 * @struct GameScene
 * @brief Jogador, dois cactos, quatro decorações e Sol acompanhados da fonte branca
 */
struct GameScene {
    MovingObject player;
    std::array<MovingObject, 2> obstacles;
    std::array<SceneObject, 4> decorations;
    EmissiveObject sun;
};

// Requer os três modelos carregados e entrega a pose inicial no universo
GameScene createGameScene();
// Ilumina e rasteriza o estado atual da cena em um novo quadro
fillpoly::Framebuffer renderGameScene(const GameScene& scene);
