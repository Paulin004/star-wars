// Star Wars - constantes do jogo (tamanho da tela, nave, tiro).
#pragma once

namespace cfg {
constexpr int largura = 960;
constexpr int altura = 540;
constexpr int naveY = 478;               // centro da nave
constexpr int margemNave = 36;           // a nave nao sai da tela
constexpr double intervaloTiro = 0.20;   // tiro automatico: 5 por segundo
constexpr double velocidadeTiro = 610;   // px/s
constexpr double respostaNave = 14;      // quanto maior, mais rapido a nave chega no alvo
constexpr double PI = 3.14159265358979;
}  // namespace cfg
