// ============================================================================
// Arquivo: Config.h
// O que e: constantes do jogo (tela, nave, tiro, vidas, itens, Terra, chefao e combo).
// Por que existe: todos os numeros "de ajuste" ficam num lugar so; para mudar a
//                 dificuldade basta alterar aqui, sem mexer nas classes.
// ============================================================================
#pragma once
#include <cmath>

namespace cfg {
// ---- Tela e nave
constexpr int largura = 960;             // largura da janela (px)
constexpr int altura = 540;              // altura da janela (px)
constexpr int naveY = 478;               // altura fixa do centro da nave (ela so anda para os lados)
constexpr int margemNave = 36;           // a nave nao sai da tela

// ---- Tiro e controle
constexpr double intervaloTiro = 0.20;   // tiro automatico: 5 por segundo
constexpr double velocidadeTiro = 610;   // px/s
constexpr double respostaNave = 14;      // quanto maior, mais rapido a nave chega no alvo

// ---- Velocidade dos asteroides (px/s). Comecam moderados e so aceleram quando os pontos sobem:
//      velocidade = base + min(pontos * aceleracaoPorPonto, aceleracaoMax)
constexpr double velocidadeReto = 95;              // reto no comeco da partida
constexpr double velocidadeZigue = 80;             // zigue-zague no comeco
constexpr double velocidadeResistente = 60;        // resistente no comeco
constexpr double aceleracaoPorPonto = 2.5;         // px/s a mais por ponto feito
constexpr double aceleracaoMax = 150;              // limite do quanto pode acelerar

// ---- Vidas
constexpr int vidasIniciais = 5;         // cada asteroide que passa sem ser destruido tira 1 vida

// ---- Power-ups (itens que caem): coracao (+1 vida), tiro triplo e escudo
constexpr double powerUpMin = 9, powerUpMax = 15;   // segundos entre um item e outro (sorteado)
constexpr double velocidadePowerUp = 125;          // px/s para baixo
constexpr int raioPowerUp = 17;                    // tamanho do item na tela
constexpr double duracaoTiroTriplo = 8;            // segundos de tiro triplo
constexpr double duracaoEscudo = 10;               // segundos de escudo (ou ate aguentar 1 batida)

// ---- Terra (no fundo, atras da nave): um circulo enorme do qual so aparece o topo
constexpr double terraRaio = 1400;                 // raio do planeta (px)
constexpr double terraTopo = 430;                  // altura do ponto mais alto da Terra na tela
constexpr double terraCentroY = terraTopo + terraRaio;   // centro do planeta (bem abaixo da tela)

// ---- Nave-mae alienigena (chefao): aparece com 30 pontos e depois a cada 50 pontos.
//      Antes dela vem um alerta de 3 s. Durante o alerta e enquanto ela esta na tela nao caem
//      asteroides novos (os que ja estao na tela ficam com metade da velocidade) e os itens
//      caem mais vezes.
constexpr int primeiroOvni = 30;                   // a primeira aparece com 30 pontos
constexpr int intervaloOvni = 50;                  // as proximas: 50 pontos depois da anterior ir embora
constexpr int vidaOvni = 30;                       // tiros para destruir a 1a nave-mae
constexpr int vidaOvniExtra = 15;                  // cada nova nave-mae tem 15 de vida a mais (30, 45, 60...)
constexpr int premioOvni = 15;                     // pontos ao destruir (vezes o combo)
constexpr int ovniY = 170;                         // altura em que ela fica parada
constexpr double velocidadeDisparo = 130;          // asteroides disparados por ela: px/s (lentos)
constexpr double tempoAlertaOvni = 3.0;            // segundos de alerta antes de ela aparecer
constexpr double lentidaoNoOvni = 0.5;             // velocidade dos asteroides que ja estavam na tela
constexpr double itensNoOvni = 1.8;                // itens caem 1,8x mais rapido durante a nave-mae

// ---- Combo: destruir seguidos multiplica os pontos (x2 a partir de 5, x3 a partir de 10)
constexpr int comboPorNivel = 5;
constexpr int multiplicadorMax = 3;

// ---- Ranking
constexpr int tamanhoRanking = 3;                  // top 3
constexpr int tamanhoNome = 12;                    // maximo de letras do nome

// ---- Fim do jogo
constexpr double tempoExplosaoNave = 1.2;          // animacao quando um asteroide bate na nave
constexpr double tempoFimDaTerra = 5.0;            // animacao da Terra explodindo (acabaram as vidas)

constexpr double PI = 3.14159265358979;

// superficieTerra(): altura (y) da superficie da Terra na coluna x da tela.
// Conta do circulo: (x - cx)^2 + (y - cy)^2 = R^2  ->  y = cy - raiz(R^2 - (x - cx)^2)
inline double superficieTerra(double x) {
    const double dx = x - largura / 2.0;
    return terraCentroY - std::sqrt(terraRaio * terraRaio - dx * dx);
}
}  // namespace cfg
