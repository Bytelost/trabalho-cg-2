#include "object.hpp"

/**
 * @file
 * @brief Objetos da cena com seus materiais e a fonte de luz
 */

// Cada material define a reflexão ambiente, difusa, especular e o expoente de brilho
SceneObject cube{
    {},
    {
        {0.08, 0.22, 0.08},
        {0.22, 0.70, 0.24},
        {0.18, 0.18, 0.18},
        16.0,
    },
};

SceneObject tetrahedron{
    {},
    {
        {0.22, 0.12, 0.04},
        {0.78, 0.42, 0.14},
        {0.20, 0.20, 0.20},
        20.0,
    },
};

SceneObject sphere{
    {},
    {
        {0.06, 0.12, 0.24},
        {0.20, 0.42, 0.80},
        {0.35, 0.35, 0.35},
        32.0,
    },
};

// Posiciona a fonte acima e à direita dos modelos com emissão branca
PointLight sun{{5.0, 8.0, 4.0}, {1.0, 1.0, 1.0}};
