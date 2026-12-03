#pragma once

#include <cstddef>
#include <map>
#include <utility>
#include <limits>
#include <vector>

namespace geometry {

// Tipo de índice usado nas tabelas da malha
using Index = std::size_t;

// Índice reservado para uma referência ausente, como a face externa de uma borda
inline constexpr Index noIndex = std::numeric_limits<Index>::max();

/**
 * @struct geometry::Vertex
 * @brief Vértice em coordenadas do universo
 * @details O campo incidentEdge indica uma aresta que toca o vértice
 */
struct Vertex {
    double x, y, z;
    Index incidentEdge = noIndex;
};

/**
 * @struct geometry::EdgeSide
 * @brief Vizinhança de uma aresta no contorno de uma face
 * @details Os campos previous e next indicam as arestas anterior e seguinte nesse contorno
 */
struct EdgeSide {
    Index face = noIndex;
    Index previous = noIndex;
    Index next = noIndex;
};

/**
 * @struct geometry::Edge
 * @brief Aresta compartilhada por até duas faces
 * @details O lado left acompanha start -> end e o lado right acompanha end -> start
 */
struct Edge {
    Index start, end;
    EdgeSide left;   // Face cujo contorno percorre start -> end
    EdgeSide right;  // Face cujo contorno percorre end -> start
};

/**
 * @struct geometry::Face
 * @brief Face poligonal da malha
 * @details A aresta incidentEdge permite iniciar o percurso do contorno
 */
struct Face {
    Index incidentEdge;
};

/**
 * @struct geometry::WingedEdgeMesh
 * @brief Malha de um objeto com vértices, arestas e faces
 * @details Cada referência usa a posição do registro no vetor correspondente
 */
struct WingedEdgeMesh {
    std::vector<Vertex> vertices;
    std::vector<Edge> edges;
    std::vector<Face> faces;
};

std::vector<Index> faceVertexIndices(const WingedEdgeMesh& mesh, Index face);

/**
 * @class geometry::MeshBuilder
 * @brief Constrói uma malha a partir de vértices e contornos
 * @details Usa os extremos de cada segmento para localizar e reutilizar arestas compartilhadas
 */
class MeshBuilder {
public:
    void addVertex(double x, double y, double z);
    void addFace(const std::vector<Index>& loop);

    WingedEdgeMesh finish() &&;

private:
    void validateFace(const std::vector<Index>& loop) const;

    WingedEdgeMesh mesh;
    std::map<std::pair<Index, Index>, Index> lookup; // Extremos ordenados da aresta para seu índice durante a construção
};

}
