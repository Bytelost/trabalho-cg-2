/**
 * @file
 * @brief Leitura dos modelos TXT usados pela aplicação
 */

#include "model_loader.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace geometry {

/**
 * @brief Carrega um modelo TXT na malha fornecida
 * @param[in] path Caminho do arquivo com registros v e f
 * @param[out] mesh Malha preenchida ao concluir a leitura
 * @details Lê as coordenadas do universo nos registros v e converte os índices dos registros f para base zero
 * @throws std::runtime_error Se o arquivo não puder ser lido ou o modelo for inconsistente
 */
void loadMesh(const std::filesystem::path& path, WingedEdgeMesh& mesh) {
    // Abre o arquivo de modelo para leitura
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Falha ao abrir " + path.string());
    }

    // Prepara a malha e a tabela temporária de arestas compartilhadas
    MeshBuilder builder;
    std::string line;
    Index lineNumber = 0;

    try {
        while (std::getline(file, line)) {
            // Remove o comentário da linha e ignora registros vazios
            ++lineNumber;
            std::istringstream input(line.substr(0, line.find('#')));
            std::string type;
            if (!(input >> type)) {
                continue;
            }
            if (type == "v") {
                // Lê as três coordenadas do vértice e verifica se são finitas
                Vertex vertex{};
                std::string extra;
                if (!(input >> vertex.x >> vertex.y >> vertex.z) || input >> extra || !std::isfinite(vertex.x) || !std::isfinite(vertex.y) || !std::isfinite(vertex.z)) {
                    throw std::runtime_error("Esperadas três coordenadas finitas");
                }
                builder.addVertex(vertex.x, vertex.y, vertex.z);
            } else if (type == "f") {
                // Lê o contorno e converte os índices para base zero
                std::vector<Index> loop;
                long long number;
                while (input >> std::ws && !input.eof()) {
                    if (!(input >> number) || number < 1) {
                        throw std::runtime_error("Índice de vértice inválido");
                    }
                    loop.push_back(static_cast<Index>(number - 1));
                }

                // Entrega o contorno ao construtor da winged-edge
                builder.addFace(loop);
            } else {
                throw std::runtime_error("Tipo de registro desconhecido");
            }
        }

        // Confere a leitura antes de entregar a malha
        if (file.bad()) {
            throw std::runtime_error("Falha durante a leitura do modelo");
        }

        // Substitui o destino somente após validar a leitura completa e a presença de faces
        mesh = std::move(builder).finish();
    } catch (const std::runtime_error& error) {
        // Acrescenta o arquivo e a linha à mensagem de erro
        throw std::runtime_error(path.string() + ", linha " + std::to_string(lineNumber) + ": " + error.what());
    }
}

}
