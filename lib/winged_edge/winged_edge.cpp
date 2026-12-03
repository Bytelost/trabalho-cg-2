/**
 * @file
 * @brief Construção dos vértices, arestas e faces da malha Winged Edge
 * @details A representação de fronteira das seções 3.2 e 3.3 usa a conectividade do sólido
 * Nesta estrutura cada aresta tem até duas faces e cada lado mantém seu próprio ciclo
 */

#include "winged_edge.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace geometry {

/**
 * @brief Recupera os vértices da face na ordem do contorno
 * @param mesh Malha à qual pertence a face
 * @param face Índice da face
 * @return Índices dos vértices na ordem de percurso
 */
std::vector<Index> faceVertexIndices(const WingedEdgeMesh& mesh, Index face) {
    // Segue as arestas pelo lado correspondente à face
    const Index first = mesh.faces[face].incidentEdge;
    Index current = first;
    std::vector<Index> vertices;
    // Segue o sentido do contorno até reencontrar a aresta de entrada
    do {
        const auto& edge = mesh.edges[current];
        const bool followsEdge = edge.left.face == face;
        vertices.push_back(followsEdge ? edge.start : edge.end);
        current = followsEdge ? edge.left.next : edge.right.next;
    } while (current != first);
    return vertices;
}

/**
 * @brief Acrescenta um vértice em coordenadas do universo
 * @param x Coordenada no eixo X
 * @param y Coordenada no eixo Y
 * @param z Coordenada no eixo Z
 */
void MeshBuilder::addVertex(double x, double y, double z) {
    // A primeira face incidente preencherá o índice da aresta deste vértice
    mesh.vertices.push_back({x, y, z});
}

/**
 * @brief Confere se o contorno pode ser inserido na malha
 * @param loop Índices dos vértices na ordem do contorno
 * @throws std::runtime_error Se houver menos de três vértices, um índice inválido, um vértice repetido ou um lado de aresta ocupado
 */
void MeshBuilder::validateFace(const std::vector<Index>& loop) const {
    // Confere se o contorno tem pelo menos três vértices
    if (loop.size() < 3) {
        throw std::runtime_error("Face com menos de três vértices");
    }

    // Guarda os vértices já visitados para detectar repetições
    std::set<Index> seen;
    for (Index i = 0; i < loop.size(); ++i) {
        // Forma um segmento do contorno e liga o último vértice ao primeiro
        const Index start = loop[i];
        const Index end = loop[(i + 1) % loop.size()];

        // Confere o índice inicial do segmento no vetor de vértices
        if (start >= mesh.vertices.size()) {
            throw std::runtime_error("Face referencia vértice inexistente");
        }

        // Rejeita um vértice que já apareceu neste contorno
        if (!seen.insert(start).second) {
            throw std::runtime_error("Vértice repetido na face");
        }

        // Procura a aresta pelos extremos ordenados para encontrá-la em ambos os sentidos
        const auto entry = lookup.find(std::minmax(start, end));
        if (entry != lookup.end()) {
            // Escolhe o lado que a nova face usaria pelo sentido do percurso
            const Edge& edge = mesh.edges[entry->second];
            const EdgeSide& side = edge.start == start ? edge.left : edge.right;

            // Rejeita a face se outra já ocupa esse lado da aresta
            if (side.face != noIndex) {
                throw std::runtime_error("Duas faces percorrem a mesma aresta no mesmo sentido");
            }
        }
    }
}

/**
 * @brief Acrescenta uma face e conecta suas arestas no contorno
 * @param loop Índices dos vértices na ordem do contorno, a partir de zero
 * @throws std::runtime_error Se o contorno não puder ser inserido na malha
 */
void MeshBuilder::addFace(const std::vector<Index>& loop) {
    // Valida o contorno antes de alterar as tabelas de conectividade
    validateFace(loop);

    // Monta a sequência de arestas na ordem do contorno
    std::vector<Index> ring;
    for (Index i = 0; i < loop.size(); ++i) {
        // Obtém os extremos do segmento e fecha o contorno no último vértice
        const Index start = loop[i];
        const Index end = loop[(i + 1) % loop.size()];

        // Ordena os extremos na chave para reconhecer a aresta nos dois sentidos
        const auto [entry, inserted] = lookup.emplace(std::minmax(start, end), mesh.edges.size());
        if (inserted) {
            mesh.edges.push_back({start, end, {}, {}});
        }

        // Guarda a aresta no contorno e liga o vértice inicial a ela
        ring.push_back(entry->second);
        mesh.vertices[start].incidentEdge = entry->second;
    }

    // Percorre as arestas para preencher o lado correspondente à nova face
    const Index face = mesh.faces.size();
    for (Index i = 0; i < ring.size(); ++i) {
        // Escolhe o lado pelo sentido do percurso
        Edge& edge = mesh.edges[ring[i]];
        EdgeSide& side = edge.start == loop[i] ? edge.left : edge.right;

        // Liga a aresta às vizinhas anterior e seguinte no ciclo da face
        const Index previous = ring[(i + ring.size() - 1) % ring.size()];
        const Index next = ring[(i + 1) % ring.size()];
        side = {face, previous, next};
    }

    // Registra uma aresta de entrada para percorrer a face
    mesh.faces.push_back({ring.front()});
}

/**
 * @brief Transfere a malha construída
 * @return Malha com os vértices, as arestas e as faces
 * @throws std::runtime_error Se a malha estiver sem faces
 */
WingedEdgeMesh MeshBuilder::finish() && {
    if (mesh.faces.empty()) {
        throw std::runtime_error("Modelo sem faces");
    }
    return std::move(mesh);
}

}
