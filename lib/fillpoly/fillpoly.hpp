#pragma once

#include "cut/cut.hpp"

namespace fillpoly {

struct Framebuffer {
    int width;
    int height;
    double originX;
    double originY;
    std::vector<ColorRGB> colors;
    std::vector<double> depths;

    Framebuffer(int width, int height, double originX = 0, double originY = 0);
};

void fillPolygon(const cut::ClippedFace& face, Framebuffer& frame);

}
