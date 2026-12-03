#pragma once

#include "cut/cut.hpp"

namespace fillpoly {

struct Framebuffer {
    int width;
    int height;
    double originX; // Coordenada de tela da primeira coluna
    double originY; // Coordenada de tela da primeira linha
    std::vector<ColorRGB> colors; // RGB linear em ordem de linhas
    std::vector<double> depths; // Menor profundidade aceita em cada pixel

    Framebuffer(int width, int height, double originX = 0, double originY = 0);
};

// A malha da cena fornece faces convexas com um único trecho coberto por linha
void fillPolygon(const cut::ClippedFace& face, Framebuffer& frame);

}
