#pragma once

#include "fillpoly/fillpoly.hpp"
#include "object.hpp"

// Oito instâncias dos modelos carregados do disco
struct GameScene {
    SceneObject player;
    std::array<SceneObject, 2> obstacles;
    std::array<SceneObject, 4> decorations;
    SceneObject solarSphere;
    PointLight sunlight;
};

GameScene createGameScene();
void updateGameScene(GameScene& scene, double elapsedSeconds, double jumpHeight);
fillpoly::Framebuffer renderGameScene(const GameScene& scene);
