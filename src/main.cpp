#include "model_loader.hpp"
#include "object.hpp"

#include <exception>
#include <iostream>

/// @brief Carrega os três modelos nas malhas globais
int main() {
    try {
        // Preenche a malha global correspondente a cada arquivo
        geometry::loadMesh("models/cubo.txt", cube.mesh);
        geometry::loadMesh("models/tetraedro.txt", tetrahedron.mesh);
        geometry::loadMesh("models/esfera.txt", sphere.mesh);
    } catch (const std::exception& error) {
        // Exibe o diagnóstico do carregador no terminal
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
