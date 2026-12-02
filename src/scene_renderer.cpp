/**
 * @file
 * @brief Pintura da cena no framebuffer
 */
#include "game_scene.hpp"

#include "camera/camera.hpp"
#include "color/color.hpp"
#include "pipeline/pipeline.hpp"

#include <algorithm>

namespace {

constexpr ColorRGB ambient{0.85, 0.85, 0.85};

/**
 * @brief Recorta e pinta um objeto usando as cores dos vértices e o Z-buffer da cena
 * @param[in,out] frame Quadro que recebe a cor e a profundidade dos pixels visíveis
 * @param object Instância com a malha posicionada no universo
 * @param colors Cores RGB na mesma ordem dos vértices da malha
 */
void draw(fillpoly::Framebuffer& frame, const SceneObject& object, const std::vector<ColorRGB>& colors) {
    for (const auto& face : cut::clipMesh(object.mesh, colors)) {
        fillpoly::fillPolygon(face, frame);
    }
}

}

/**
 * @brief Produz o quadro da cena usando projeção, recorte, iluminação e FillPoly
 * @param scene Cena já posicionada em coordenadas do universo
 * @return Framebuffer com toda a cena em coordenadas de tela
 */
fillpoly::Framebuffer renderGameScene(const GameScene& scene) {
    fillpoly::Framebuffer frame(static_cast<int>(pipeline::viewportWidth), static_cast<int>(pipeline::viewportHeight),
                                pipeline::viewportX, pipeline::viewportY);

    // Pinta o céu e a areia como fundo do framebuffer
    for (int y = 0; y < frame.height; ++y) {
        const double t = static_cast<double>(y) / frame.height;
        const ColorRGB sky{0.38 + 0.52*t, 0.72 + 0.18*t, 0.86 - 0.08*t};
        std::fill_n(frame.colors.begin() + static_cast<std::size_t>(y) * frame.width, frame.width,
                    t < 0.55 ? sky : ColorRGB{0.68, 0.51, 0.32});
    }

    // Na projeção ortográfica todos os vértices usam a mesma direção para o observador
    const auto& n = camera::getCameraBasis().n;
    const std::array viewDirection{-n[0], -n[1], -n[2]};
    const auto drawLit = [&](const SceneObject& object) {
        const auto colors = color::calculateVertexColors(object, scene.sunlight, ambient, viewDirection);
        draw(frame, object, colors);
    };

    drawLit(scene.player);
    for (const auto& obstacle : scene.obstacles) drawLit(obstacle);
    for (const auto& decoration : scene.decorations) drawLit(decoration);

    // Representa a emissão do Sol com uma cor própria
    const auto& solarSphere = scene.solarSphere;
    draw(frame, solarSphere, std::vector<ColorRGB>(solarSphere.mesh.vertices.size(), {1.0, 0.86, 0.20}));
    return frame;
}
