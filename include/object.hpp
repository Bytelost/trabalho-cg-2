#pragma once

#include "winged_edge/winged_edge.hpp"

#include <array>

/**
 * @struct ColorRGB
 * @brief Intensidades dos canais vermelho, verde e azul
 */
struct ColorRGB {
    double red;
    double green;
    double blue;
};

/**
 * @struct Material
 * @brief Coeficientes RGB de reflexão ambiente, difusa e especular e expoente de brilho
 */
struct Material {
    ColorRGB ka; // Reflexão ambiente em R, G e B
    ColorRGB kd; // Reflexão difusa em R, G e B
    ColorRGB ks; // Reflexão especular em R, G e B
    double shininess; // Expoente do brilho especular
    ColorRGB emission{}; // Cor própria da superfície emissora
};

/**
 * @struct SceneObject
 * @brief Malha Winged Edge associada ao material usado para iluminar seus vértices
 */
struct SceneObject {
    geometry::WingedEdgeMesh mesh{}; // Topologia e coordenadas da instância
    Material material;
};

// Malha para desenho, vértices em repouso e pivô inicial no universo
struct MovingObject {
    SceneObject object;
    std::vector<geometry::Vertex> restVertices; // Cópia em coordenadas do universo antes da animação
    std::array<double, 3> initialPosition; // Origem do modelo após escala e posicionamento na cena
};

// Fator de atenuação definido para a fonte conforme a seção de atenuação das aulas
struct Attenuation {
    double constant;  // c1, termo independente da distância
    double linear;    // c2, coeficiente de d
    double quadratic; // c3, coeficiente de d ao quadrado
};

// Fonte usada nos termos difuso e especular da cena
struct PointLight {
    std::array<double, 3> position; // Centro da fonte no universo
    ColorRGB intensity;             // Intensidade direta em R, G e B
    Attenuation attenuation;
};

/**
 * @struct EmissiveObject
 * @brief Reúne a malha Winged Edge móvel, a fonte pontual no centro e a cor usada para desenhá-la
 */
struct EmissiveObject {
    MovingObject body;
    PointLight light;
    double endX; // Posição final do centro no eixo X do universo
};

// A main carrega os modelos uma vez e a cena copia cada malha ao instanciar um papel
extern geometry::WingedEdgeMesh cube;
extern geometry::WingedEdgeMesh pyramid;
extern geometry::WingedEdgeMesh sphere;

extern const Material playerMaterial;
extern const Material cactusMaterial;
extern const Material decorationMaterial;
extern const Material sunMaterial;
