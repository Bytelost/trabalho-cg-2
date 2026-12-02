/**
 * @file
 * @brief Objetos da cena com seus materiais e a fonte de luz
 */
#include "object.hpp"

/**
 * @struct ColorRGB
 * @brief Intensidades dos canais vermelho, verde e azul
 */

/**
 * @struct Material
 * @brief Coeficientes RGB de reflexão ambiente, difusa e especular e expoente de brilho
 */

/**
 * @struct SceneObject
 * @brief Malha Winged Edge associada ao material usado para iluminar seus vértices
 */

/**
 * @struct PointLight
 * @brief Posição no universo e intensidade RGB emitida pela fonte pontual
 */


// Cada material define a reflexão ambiente, difusa, especular e o expoente de brilho
SceneObject cube{
    {},
    {
        {0.62, 0.045, 0.032},
        {0.96, 0.10, 0.065},
        {0.18, 0.18, 0.18},
        16.0,
    },
};

SceneObject pyramid{
    {},
    {
        {0.08, 0.37, 0.15},
        {0.15, 0.69, 0.26},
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
PointLight sun{{4.8, 3.55, 0.5}, {1.0, 1.0, 1.0}};
