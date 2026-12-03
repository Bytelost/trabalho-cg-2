/**
 * @file
 * @brief Malhas dos modelos TXT e materiais usados pelos elementos do jogo
 */
#include "object.hpp"

/**
 * @struct Attenuation
 * @brief Coeficientes da fonte pontual usados no fator min(1, 1 / (c1 + c2 d + c3 d²))
 * @details A distância d é medida entre o centro do Sol e o vértice no universo
 */

/**
 * @struct PointLight
 * @brief Posição e emissão RGB da fonte usada nas parcelas difusa e especular
 * @details A montagem e o movimento da cena mantêm a fonte no centro da malha solar
 */

/**
 * @struct MovingObject
 * @brief Instância transformada e pose em repouso a partir da qual cada quadro é calculado
 * @details Os vértices em repouso preservam a escala inicial e evitam acúmulo de deslocamento
 */

// Os modelos guardam somente a geometria compartilhada pelas instâncias
geometry::WingedEdgeMesh cube;
geometry::WingedEdgeMesh pyramid;
geometry::WingedEdgeMesh sphere;

// Cada material refletor define Ka, Kd, Ks e o expoente especular nessa ordem
// O jogador reflete predominantemente o canal vermelho
const Material playerMaterial{
    {0.62, 0.045, 0.032}, {0.96, 0.10, 0.065}, {0.18, 0.18, 0.18}, 16.0
};

// As esferas da pista refletem predominantemente o canal verde
const Material cactusMaterial{
    {0.08, 0.37, 0.15}, {0.15, 0.69, 0.26}, {0.20, 0.20, 0.20}, 20.0
};

// As pirâmides de fundo têm amarelo difuso e baixo brilho especular
const Material decorationMaterial{
    {0.68, 0.47, 0.08}, {0.94, 0.70, 0.18}, {0.03, 0.03, 0.03}, 8.0
};

// A superfície do Sol tem emissão amarela e a fonte pontual no centro ilumina a cena em branco
const Material sunMaterial{{}, {}, {}, 1.0, {1.0, 0.86, 0.20}};
