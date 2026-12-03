// Star Wars - regras de uma partida: tiro automatico, criacao dos asteroides, pontos e colisao.
// Nao usa SDL nem OpenCV: por isso pode ser testada sozinha (testes/teste_logica.cpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>
#include "Asteroide.h"
#include "Colisao.h"
#include "Config.h"
#include "Explosao.h"
#include "Laser.h"

using namespace std;

// O que aconteceu em um passo (usado para tocar os sons).
struct Eventos {
    int destruidos = 0;       // asteroides destruidos neste passo
    int acertosResistente = 0;  // tiros em asteroide resistente que ainda nao quebrou
    bool bateu = false;       // asteroide encostou na nave
};

class Partida {
    mt19937 gerador;
    double proximoAsteroide = 1.0, recarga = 0;
    const Mascara* mascaraNave;
    const Mascara* mascaras[3];

    double sortear(double a, double b) { return uniform_real_distribution<double>(a, b)(gerador); }

public:
    double naveX = cfg::largura / 2.0;
    int pontos = 0;
    double tempo = 0;
    bool perdeu = false;
    vector<Asteroide> asteroides;
    vector<Laser> tiros;
    vector<Explosao> explosoes;

    Partida(const Mascara& nave, const Mascara& reto, const Mascara& zigue, const Mascara& resistente,
            unsigned semente = random_device{}())
        : gerador(semente), mascaraNave(&nave), mascaras{&reto, &zigue, &resistente} {}

    const Mascara& mascara(TipoAsteroide t) const { return *mascaras[static_cast<int>(t)]; }

    // Quais tipos podem aparecer: so retos no inicio; zigue-zague a partir de 5 pontos; resistentes a partir de 15.
    TipoAsteroide sortearTipo() {
        const double r = sortear(0, 1);
        if (pontos >= 15 && r < 0.18) return TipoAsteroide::Resistente;
        if (pontos >= 5 && r < 0.50) return TipoAsteroide::ZigueZague;
        return TipoAsteroide::Reto;
    }

    Asteroide criar(TipoAsteroide tipo, double x) const {
        Asteroide a;
        a.tipo = tipo;
        a.x = a.xBase = x;
        a.y = -mascara(tipo).altura / 2.0;
        const double extra = min(pontos * 4.0, 140.0);   // fica mais rapido com os pontos
        switch (tipo) {
            case TipoAsteroide::Reto: a.velocidade = 140 + extra; break;
            case TipoAsteroide::ZigueZague: a.velocidade = 115 + extra * 0.8; break;
            case TipoAsteroide::Resistente: a.velocidade = 80 + extra * 0.5; a.vida = 3; break;
        }
        return a;
    }

    void criarAsteroide() {
        const TipoAsteroide tipo = sortearTipo();
        const double meia = mascara(tipo).largura / 2.0 + 8;
        Asteroide a;
        if (tipo == TipoAsteroide::ZigueZague) {
            const double amplitude = sortear(80, 150);
            a = criar(tipo, sortear(meia + amplitude, cfg::largura - meia - amplitude));
            a.amplitude = amplitude;
            a.frequencia = sortear(0.45, 0.85);
            a.fase = sortear(0, 2 * cfg::PI);
            a.x = a.xBase + a.amplitude * sin(a.fase);
        } else {
            a = criar(tipo, sortear(meia, cfg::largura - meia));
        }
        asteroides.push_back(a);
    }

    // Avanca a partida dt segundos. alvoX = posicao pedida pela cabeca.
    Eventos avancar(double dt, double alvoX) {
        Eventos ev;
        if (perdeu) return ev;
        tempo += dt;
        alvoX = clamp(alvoX, double(cfg::margemNave), double(cfg::largura - cfg::margemNave));
        naveX += (alvoX - naveX) * (1 - exp(-cfg::respostaNave * dt));

        // Tiro automatico
        recarga -= dt;
        if (recarga <= 0) { tiros.push_back({naveX, cfg::naveY - 35.0}); recarga += cfg::intervaloTiro; }
        for (auto& t : tiros) t.y -= cfg::velocidadeTiro * dt;

        // Novos asteroides (cada vez mais frequentes)
        proximoAsteroide -= dt;
        if (proximoAsteroide <= 0) {
            criarAsteroide();
            proximoAsteroide = max(0.45, 1.05 - pontos * 0.012);
        }

        for (auto it = asteroides.begin(); it != asteroides.end();) {
            it->mover(dt);
            const Mascara& m = mascara(it->tipo);
            const int ax = int(it->x), ay = int(it->y);
            auto acerto = find_if(tiros.begin(), tiros.end(), [&](const Laser& t) {
                return tocaRetangulo(m, ax, ay, {int(t.x) - 2, int(t.y) - 11, 5, 22});
            });
            if (acerto != tiros.end()) {
                tiros.erase(acerto);
                if (--it->vida <= 0) {
                    pontos += it->pontos();
                    explosoes.push_back({it->x, it->y, 0, m.largura / 70.0});
                    ++ev.destruidos;
                    it = asteroides.erase(it);
                    continue;
                }
                it->piscar = 0.12;
                ++ev.acertosResistente;
            }
            if (colidem(m, ax, ay, *mascaraNave, int(naveX), cfg::naveY)) {
                perdeu = true;
                ev.bateu = true;
                explosoes.push_back({naveX, double(cfg::naveY), 0, 1.6});
                return ev;
            }
            if (it->y - m.altura / 2.0 > cfg::altura) it = asteroides.erase(it);
            else ++it;
        }
        tiros.erase(remove_if(tiros.begin(), tiros.end(), [](const Laser& t) { return t.y < -12; }), tiros.end());
        avancarExplosoes(dt);
        return ev;
    }

    void avancarExplosoes(double dt) {
        for (auto& e : explosoes) e.tempo += dt;
        explosoes.erase(remove_if(explosoes.begin(), explosoes.end(),
                                       [](const Explosao& e) { return e.terminou(); }), explosoes.end());
    }
};
