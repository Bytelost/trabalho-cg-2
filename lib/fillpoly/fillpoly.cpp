/**
 * @file
 * @brief Preenchimento incremental de polígonos com cor Gouraud e teste de profundidade
 * @details As faces convexas dos modelos permitem um único intervalo por linha
 * A cobertura segue o intervalo fechado no mínimo e aberto no máximo da seção 6.9.2
 * Para faces côncavas a mesma seção descreve a ordenação e o pareamento de todas as interseções
 */

#include "fillpoly.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

/**
 * @struct fillpoly::Framebuffer
 * @brief Buffers de cor e profundidade indexados por linha e coluna a partir da origem do viewport
 */

namespace fillpoly {
namespace {

/**
 * @brief Interseção de uma aresta com a scanline, com X, profundidade e RGB
 */
struct Sample {
    double x;
    double depth;
    ColorRGB color;
};

/**
 * @brief Amostras mais à esquerda e à direita na mesma linha do framebuffer
 */
struct Scanline {
    Sample left{std::numeric_limits<double>::infinity(), 0, {}};
    Sample right{-std::numeric_limits<double>::infinity(), 0, {}};
};

/**
 * @brief Calcula quanto cada canal varia a cada linha ou pixel
 * @param start Cor inicial do segmento
 * @param end Cor final do segmento
 * @param distance Distância entre as duas amostras ao longo do eixo interpolado
 * @return Variação de R, G e B por unidade
 */
ColorRGB colorStep(const ColorRGB& start, const ColorRGB& end, double distance) {
    return {
        (end.red - start.red) / distance,
        (end.green - start.green) / distance,
        (end.blue - start.blue) / distance,
    };
}

/**
 * @brief Converte uma coordenada no primeiro pixel coberto pelo segmento
 * @param coordinate Coordenada contínua relativa à origem do framebuffer
 * @param limit Largura ou altura do framebuffer em pixels
 * @return Teto da coordenada limitado ao intervalo fechado entre zero e limit
 */
int pixelBoundary(double coordinate, int limit) {
    return static_cast<int>(std::clamp(std::ceil(coordinate), 0.0, static_cast<double>(limit)));
}

/**
 * @brief Interpola a cor e a profundidade entre os extremos da scanline
 * @param line Interseções esquerda e direita
 * @param y Linha do framebuffer
 * @param[in,out] frame Destino de cor e profundidade
 */
void fillSpan(const Scanline& line, int y, Framebuffer& frame) {
    // Arredonda os extremos para os índices inteiros e limita o intervalo à largura do quadro
    const auto& [left, right] = line;
    const int first = pixelBoundary(left.x, frame.width);
    // O primeiro inteiro maior ou igual a X direito já pertence ao intervalo seguinte
    const int end = pixelBoundary(right.x, frame.width);
    if (first >= end) {
        return;
    }

    // Calcula uma taxa RGB para a scanline entre X0 e X1
    const double dx = right.x - left.x;
    const ColorRGB rgbStep = dx > 0 ? colorStep(left.color, right.color, dx) : ColorRGB{};
    const double offset = first - left.x;
    ColorRGB color{
        left.color.red + offset * rgbStep.red,
        left.color.green + offset * rgbStep.green,
        left.color.blue + offset * rgbStep.blue,
    };

    // Avança a profundidade separadamente para o Z-buffer
    const double depthStep = dx > 0 ? (right.depth - left.depth) / dx : 0;
    double depth = left.depth + offset * depthStep;
    std::size_t pixel = static_cast<std::size_t>(y) * frame.width + first;
    for (int x = first; x < end; ++x, ++pixel) {
        // Só o fragmento mais próximo substitui a cor e a profundidade armazenadas
        if (depth < frame.depths[pixel]) {
            frame.depths[pixel] = depth;
            frame.colors[pixel] = color;
        }
        // Avança uma coluna mesmo quando a amostra fica oculta
        color.red += rgbStep.red;
        color.green += rgbStep.green;
        color.blue += rgbStep.blue;
        depth += depthStep;
    }
}

}

/**
 * @brief Inicializa o quadro com fundo preto e profundidade livre
 * @param width Largura em pixels
 * @param height Altura em pixels
 * @param originX Origem horizontal do viewport na tela
 * @param originY Origem vertical do viewport na tela
 * @throws std::invalid_argument Se a largura ou a altura for menor ou igual a zero
 */
Framebuffer::Framebuffer(int width, int height, double originX, double originY)
    : width(width), height(height), originX(originX), originY(originY) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("O framebuffer deve ter dimensões positivas");
    }
    // Inicializa as cores em zero e deixa qualquer profundidade finita passar no primeiro teste
    const auto pixels = static_cast<std::size_t>(width) * height;
    colors.resize(pixels);
    depths.assign(pixels, std::numeric_limits<double>::infinity());
}

/**
 * @brief Preenche uma face convexa com um intervalo por scanline
 * @param face Contorno recortado com posição de tela, profundidade e RGB
 * @param[in,out] frame Destino compartilhado pelas faces da cena
 */
void fillPolygon(const cut::ClippedFace& face, Framebuffer& frame) {
    if (face.vertices.size() < 3) {
        return;
    }

    std::vector<Scanline> lines(frame.height);
    int firstRow = frame.height;
    int endRow = 0;

    // Percorre cada aresta do vértice superior ao inferior
    for (std::size_t i = 0; i < face.vertices.size(); ++i) {
        const auto* top = &face.vertices[i];
        const auto* bottom = &face.vertices[(i + 1) % face.vertices.size()];
        if (top->screen[1] > bottom->screen[1]) {
            std::swap(top, bottom);
        }

        const double topY = top->screen[1] - frame.originY;
        const double bottomY = bottom->screen[1] - frame.originY;
        // Inclui a primeira linha inteira e exclui o extremo inferior para tratar vértices compartilhados
        const int first = pixelBoundary(topY, frame.height);
        const int end = pixelBoundary(bottomY, frame.height);
        if (first >= end) {
            continue;
        }

        // Calcula as taxas da aresta uma vez
        const double dy = bottomY - topY;
        const double xStep = (bottom->screen[0] - top->screen[0]) / dy;
        const double depthStep = (bottom->screen[2] - top->screen[2]) / dy;
        const ColorRGB rgbStep = colorStep(top->color, bottom->color, dy);

        // Ajusta o ponto inicial para a primeira scanline inteira
        const double offset = first - topY;
        Sample point{
            top->screen[0] - frame.originX + offset * xStep,
            top->screen[2] + offset * depthStep,
            {top->color.red + offset * rgbStep.red,
             top->color.green + offset * rgbStep.green,
             top->color.blue + offset * rgbStep.blue},
        };

        // Guarda as interseções esquerda e direita de cada linha
        firstRow = std::min(firstRow, first);
        endRow = std::max(endRow, end);
        for (int y = first; y < end; ++y) {
            auto& line = lines[y];
            if (point.x < line.left.x) line.left = point;
            if (point.x > line.right.x) line.right = point;

            // Soma os incrementos de uma linha inteira antes de visitar o próximo Y
            point.x += xStep;
            point.depth += depthStep;
            point.color.red += rgbStep.red;
            point.color.green += rgbStep.green;
            point.color.blue += rgbStep.blue;
        }
    }

    // Pinta da primeira à última scanline coberta pela face
    for (int y = firstRow; y < endRow; ++y) {
        fillSpan(lines[y], y, frame);
    }
}

}
