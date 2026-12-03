/**
 * @file
 * @brief Entrada do jogo e carregamento dos modelos da cena
 */
#include "game_scene.hpp"
#include "model_loader.hpp"
#include "object.hpp"
#include "web_server.hpp"

#include <exception>
#include <iostream>

/**
 * @brief Carrega as malhas e inicia o servidor local
 * @return Zero ao encerrar normalmente ou um se ocorrer uma exceção na inicialização ou execução
 */
int main() {
    try {
        // Preenche a malha global correspondente a cada arquivo
        geometry::loadMesh("models/cubo.txt", cube);
        geometry::loadMesh("models/piramide.txt", pyramid);
        geometry::loadMesh("models/esfera.txt", sphere);

        // Instancia os modelos antes de atender aos pedidos de quadros
        auto scene = createGameScene();
        runWebServer(scene);
    } catch (const std::exception& error) {
        // Exibe o diagnóstico do carregamento ou da execução do servidor no terminal
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
