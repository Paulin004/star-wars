// ============================================================================
// Arquivo: Partida.h
// O que e: as regras de UMA partida: nave, tiro automatico, asteroides, nave-mae
//          alienigena (que dispara asteroides), itens, colisoes (nave e Terra), combo,
//          pontos e vidas.
// Como funciona: o Jogo chama avancar(dt, alvoX) a cada quadro; a Partida move
//                tudo e devolve um Eventos dizendo o que aconteceu (para os sons).
// Nao usa SDL nem OpenCV (so contas), por isso pode ser testada sozinha.
// ============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <random>
#include <vector>
#include "Asteroide.h"
#include "Colisao.h"
#include "Config.h"
#include "Explosao.h"
#include "Laser.h"
#include "Ovni.h"
#include "PowerUp.h"

using namespace std;

// Eventos: o que aconteceu em um passo (o Jogo usa para tocar sons e mostrar mensagens).
struct Eventos {
    int destruidos = 0;       // asteroides destruidos neste passo
    int acertosResistente = 0;  // tiros em asteroide resistente que ainda nao quebrou
    bool bateu = false;       // asteroide acertou a nave
    int atingiramTerra = 0;   // asteroides que bateram na Terra (cada um tira 1 vida)
    int pegouPowerUp = -1;    // tipo do item pego neste passo (-1 = nenhum)
    bool escudoSalvou = false;  // o escudo aguentou uma batida
    bool alertaOvni = false;    // comecou o alerta da nave-mae (ela aparece daqui a 3 s)
    bool ovniApareceu = false;  // a nave-mae entrou na tela
    bool ovniAtirou = false;    // a nave-mae disparou um asteroide
    int acertosOvni = 0;        // tiros que acertaram a nave-mae (sem destruir)
    bool ovniDestruido = false; // a nave-mae foi destruida
    int subiuCombo = 0;       // novo multiplicador (2 ou 3) alcancado neste passo (0 = nao subiu)
};

class Partida {
    mt19937 gerador;   // gerador de numeros aleatorios (posicao e tipo dos asteroides e itens)
    double proximoAsteroide = 1.0;   // segundos ate o proximo asteroide
    double recarga = 0;              // segundos ate o proximo tiro
    double proximoPowerUp = 8;   // primeiro item aparece depois de 8 segundos
    const Mascara* mascaraNave;      // mascaras de colisao (vem dos Sprites do Jogo)
    const Mascara* mascaras[3];      // uma para cada tipo de asteroide
    const Mascara* mascaraOvni;      // mascara de colisao da nave-mae
    int proximoOvni = cfg::primeiroOvni;   // pontos em que aparece a proxima nave-mae (a 1a: 30)

    // agendarProximoOvni(): a proxima nave-mae vem 50 pontos depois de a atual ser destruida.
    void agendarProximoOvni() { proximoOvni = pontos + cfg::intervaloOvni; }

    int pontosNoUltimoOvni = 0;   // pontos quando a ultima nave-mae foi destruida

    // dificuldade(): pontos feitos DESDE a ultima nave-mae destruida (no comeco, desde o inicio).
    // A velocidade e a frequencia dos asteroides dependem disso: quando a nave-mae morre,
    // os asteroides voltam na velocidade do inicio e vao acelerando de novo.
    int dificuldade() const { return pontos - pontosNoUltimoOvni; }

    // somarPontos(): pontos com combo (cada destruido seguido aumenta o combo e o multiplicador).
    void somarPontos(int base, Eventos& ev) {
        const int antes = multiplicador();
        ++combo;
        if (multiplicador() > antes) ev.subiuCombo = multiplicador();
        pontos += base * multiplicador();
    }

    // perderVida(): algo bateu na Terra. Retorna true se acabaram as vidas (a Terra explode).
    bool perderVida(Eventos& ev) {
        combo = 0;
        ++ev.atingiramTerra;
        if (--vidas > 0) return false;
        vidas = 0;
        perdeu = true;
        acabaramVidas = true;   // a nave sobrevive, mas a Terra explode (animacao no Jogo)
        return true;
    }

    // naveAtingida(): asteroide acertou a nave. Retorna true se a partida acabou
    // (false = o escudo aguentou).
    bool naveAtingida(Eventos& ev) {
        if (escudo > 0) { escudo = 0; ev.escudoSalvou = true; return false; }
        perdeu = true;
        ev.bateu = true;
        explosoes.push_back({naveX, double(cfg::naveY), 0, 1.6});
        return true;
    }

    // sortear(): numero aleatorio entre a e b.
    double sortear(double a, double b) { return uniform_real_distribution<double>(a, b)(gerador); }

public:
    double naveX = cfg::largura / 2.0;   // posicao da nave (so anda na horizontal)
    int pontos = 0;
    double tempo = 0;                    // duracao da partida (segundos)
    bool perdeu = false;                 // true = acabou a partida
    int vidas = cfg::vidasIniciais;
    bool acabaramVidas = false;   // true se a partida acabou por falta de vidas (e nao por batida)
    vector<Asteroide> asteroides;
    vector<Laser> tiros;
    vector<Explosao> explosoes;
    vector<PowerUp> powerUps;
    double tiroTriplo = 0;   // segundos que ainda faltam de tiro triplo (0 = desligado)
    double escudo = 0;       // segundos que ainda faltam de escudo (0 = desligado)
    int combo = 0;           // asteroides destruidos seguidos (zera quando um bate na Terra)
    double alertaOvni = 0;   // segundos que faltam do alerta da nave-mae (0 = sem alerta)
    optional<Ovni> ovni;     // a nave-mae (vazia quando nao esta na tela)
    int ovnisDestruidos = 0; // quantas naves-mae ja foram destruidas (a proxima vem mais forte)

    // Construtor: recebe as mascaras de colisao da nave, dos 3 asteroides e da nave-mae.
    Partida(const Mascara& nave, const Mascara& reto, const Mascara& zigue, const Mascara& resistente,
            const Mascara& naveMae, unsigned semente = random_device{}())
        : gerador(semente), mascaraNave(&nave), mascaras{&reto, &zigue, &resistente}, mascaraOvni(&naveMae) {}

    // multiplicador(): x1 com combo 0-4, x2 com 5-9, x3 com 10 ou mais.
    int multiplicador() const { return min(cfg::multiplicadorMax, 1 + combo / cfg::comboPorNivel); }

    // calmaria(): alerta ou nave-mae na tela -> nao caem asteroides novos e os outros ficam lentos.
    bool calmaria() const { return alertaOvni > 0 || ovni.has_value(); }

    // mascara(): mascara de colisao de um tipo de asteroide.
    const Mascara& mascara(TipoAsteroide t) const { return *mascaras[static_cast<int>(t)]; }

    // sortearTipo(): quais tipos podem aparecer: so retos no inicio; zigue-zague a partir de 5 pontos;
    // resistentes a partir de 15.
    TipoAsteroide sortearTipo() {
        const double r = sortear(0, 1);
        if (pontos >= 15 && r < 0.18) return TipoAsteroide::Resistente;
        if (pontos >= 5 && r < 0.50) return TipoAsteroide::ZigueZague;
        return TipoAsteroide::Reto;
    }

    // criar(): monta um asteroide do tipo pedido, acima da tela, com a velocidade do tipo.
    Asteroide criar(TipoAsteroide tipo, double x) const {
        Asteroide a;
        a.tipo = tipo;
        a.x = a.xBase = x;
        a.y = -mascara(tipo).altura / 2.0;
        // Comeca numa velocidade moderada e so acelera quando os pontos sobem (desde a ultima nave-mae).
        const double extra = min(dificuldade() * cfg::aceleracaoPorPonto, cfg::aceleracaoMax);
        switch (tipo) {
            case TipoAsteroide::Reto: a.velocidade = cfg::velocidadeReto + extra; break;
            case TipoAsteroide::ZigueZague: a.velocidade = cfg::velocidadeZigue + extra * 0.8; break;
            case TipoAsteroide::Resistente: a.velocidade = cfg::velocidadeResistente + extra * 0.5; a.vida = 3; break;
        }
        return a;
    }

    // criarAsteroide(): sorteia tipo e posicao e coloca um asteroide novo na lista.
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

    // criarPowerUp(): sorteia um item. O coracao so aparece se o jogador ja perdeu alguma vida.
    void criarPowerUp() {
        PowerUp p;
        const int tipos = vidas < cfg::vidasIniciais ? 3 : 2;
        const int r = int(sortear(0, tipos));
        p.tipo = tipos == 3 ? TipoPowerUp(min(r, 2)) : (r == 0 ? TipoPowerUp::TiroTriplo : TipoPowerUp::Escudo);
        p.x = sortear(60, cfg::largura - 60);
        p.y = -cfg::raioPowerUp;
        powerUps.push_back(p);
    }

    // aplicar(): efeito do item que a nave pegou. Pegar outro igual so reinicia o tempo (nao acumula).
    void aplicar(TipoPowerUp tipo) {
        if (tipo == TipoPowerUp::Vida) vidas = min(vidas + 1, cfg::vidasIniciais);
        else if (tipo == TipoPowerUp::TiroTriplo) tiroTriplo = cfg::duracaoTiroTriplo;
        else escudo = cfg::duracaoEscudo;
    }

    // avancar(): avanca a partida dt segundos. alvoX = posicao pedida pela cabeca.
    // Ordem: 1) nave  2) tempo dos poderes  3) tiros  4) itens  5) alerta, nave-mae e novos asteroides
    //        6) nave-mae: move, dispara asteroides, leva tiro  7) cada asteroide  8) limpeza
    Eventos avancar(double dt, double alvoX) {
        Eventos ev;
        if (perdeu) return ev;
        tempo += dt;
        alvoX = clamp(alvoX, double(cfg::margemNave), double(cfg::largura - cfg::margemNave));
        // 1) A nave anda uma fracao do caminho ate o alvo (suavizacao: tira o tremor da deteccao).
        naveX += (alvoX - naveX) * (1 - exp(-cfg::respostaNave * dt));

        // 2) Tempo dos poderes acabando
        tiroTriplo = max(0.0, tiroTriplo - dt);
        escudo = max(0.0, escudo - dt);

        // 3) Tiro automatico (com tiro triplo: mais dois lasers indo em diagonal)
        recarga -= dt;
        if (recarga <= 0) {
            tiros.push_back({naveX, cfg::naveY - 35.0});
            if (tiroTriplo > 0) {
                tiros.push_back({naveX - 14, cfg::naveY - 30.0, -170});
                tiros.push_back({naveX + 14, cfg::naveY - 30.0, 170});
            }
            recarga += cfg::intervaloTiro;
        }
        for (auto& t : tiros) { t.y -= cfg::velocidadeTiro * dt; t.x += t.vx * dt; }

        // 4) Itens (power-ups): de tempos em tempos cai um; se a nave encostar, ganha o poder
        proximoPowerUp -= dt * (ovni ? cfg::itensNoOvni : 1.0);   // com a nave-mae, caem mais itens
        if (proximoPowerUp <= 0) { criarPowerUp(); proximoPowerUp = sortear(cfg::powerUpMin, cfg::powerUpMax); }
        for (auto it = powerUps.begin(); it != powerUps.end();) {
            it->mover(dt);
            const int r = cfg::raioPowerUp;
            if (tocaRetangulo(*mascaraNave, int(naveX), cfg::naveY, {int(it->x) - r, int(it->y) - r, 2 * r, 2 * r})) {
                aplicar(it->tipo);
                ev.pegouPowerUp = int(it->tipo);
                it = powerUps.erase(it);
            } else if (it->y > cfg::superficieTerra(it->x)) {
                it = powerUps.erase(it);   // a nave nao pegou: o item some ao chegar na Terra
            } else {
                ++it;
            }
        }

        // 5) Nave-mae: com 30 pontos (e depois a cada 50) comeca um alerta de 3 s; no fim ela aparece.
        if (pontos >= proximoOvni && !calmaria()) { alertaOvni = cfg::tempoAlertaOvni; ev.alertaOvni = true; }
        if (alertaOvni > 0) {
            alertaOvni -= dt;
            if (alertaOvni <= 0) {   // cada nova nave-mae tem mais vida: 30, 45, 60...
                alertaOvni = 0;
                ovni = Ovni(cfg::vidaOvni + cfg::vidaOvniExtra * ovnisDestruidos);
                ev.ovniApareceu = true;
            }
        }
        //    Asteroides novos (cada vez mais frequentes), mas nao durante o alerta nem com a nave-mae.
        proximoAsteroide -= dt;
        if (proximoAsteroide <= 0 && !calmaria()) {
            criarAsteroide();
            proximoAsteroide = max(0.45, 1.05 - dificuldade() * 0.012);   // cada vez mais frequentes (zera com a nave-mae)
        }
        const double lentidao = calmaria() ? cfg::lentidaoNoOvni : 1.0;   // os asteroides que sobraram ficam lentos

        // 6) Nave-mae: move, dispara asteroides mirados na nave e leva tiros
        if (ovni) {
            ovni->mover(dt);
            Asteroide disparo = criar(TipoAsteroide::Reto, ovni->x);   // asteroide normal, so que mirado
            if (ovni->disparar(dt, naveX, cfg::naveY, disparo)) { asteroides.push_back(disparo); ev.ovniAtirou = true; }
            for (auto t = tiros.begin(); t != tiros.end();) {
                // laser encostou num pixel opaco da nave-mae?
                if (tocaRetangulo(*mascaraOvni, int(ovni->x), int(ovni->y), {int(t->x) - 2, int(t->y) - 11, 5, 22})) {
                    t = tiros.erase(t);
                    ovni->piscar = 0.08;
                    if (--ovni->vida <= 0) break;
                    ++ev.acertosOvni;
                } else {
                    ++t;
                }
            }
            if (ovni->vida <= 0) {   // destruida: varias explosoes em sequencia e pontos com combo
                for (int k = 0; k < 6; ++k)
                    explosoes.push_back({ovni->x + (k - 2.5) * 35, ovni->y + (k % 2 ? 15.0 : -10.0), -0.08 * k, 1.6});
                somarPontos(cfg::premioOvni, ev);
                ovni.reset();
                ++ovnisDestruidos;
                pontosNoUltimoOvni = pontos;   // a velocidade dos asteroides volta a do inicio
                agendarProximoOvni();
                ev.ovniDestruido = true;
            }
        }

        // 7) Cada asteroide (os normais ficam lentos na calmaria; os disparados pela nave-mae nao)
        for (auto it = asteroides.begin(); it != asteroides.end();) {
            it->mover(it->disparado ? dt : dt * lentidao);
            const Mascara& m = mascara(it->tipo);
            const int ax = int(it->x), ay = int(it->y);
            // 7a) Algum laser encostou neste asteroide? (colisao por pixel com o retangulo do laser)
            auto acerto = find_if(tiros.begin(), tiros.end(), [&](const Laser& t) {
                return tocaRetangulo(m, ax, ay, {int(t.x) - 2, int(t.y) - 11, 5, 22});
            });
            if (acerto != tiros.end()) {
                tiros.erase(acerto);
                if (--it->vida <= 0) {
                    somarPontos(it->pontos(), ev);   // pontos x multiplicador do combo
                    explosoes.push_back({it->x, it->y, 0, m.largura / 70.0});
                    ++ev.destruidos;
                    it = asteroides.erase(it);
                    continue;
                }
                it->piscar = 0.12;
                ++ev.acertosResistente;
            }
            // 7b) O asteroide bateu na nave? (pixel opaco com pixel opaco). O escudo aguenta 1 batida.
            if (colidem(m, ax, ay, *mascaraNave, int(naveX), cfg::naveY)) {
                explosoes.push_back({it->x, it->y, 0, m.largura / 70.0});
                it = asteroides.erase(it);
                if (naveAtingida(ev)) return ev;
                continue;
            }
            // 7c) Bateu na Terra (o centro passou um pouco da superficie): impacto e -1 vida; o combo zera.
            if (it->y + m.altura * 0.2 >= cfg::superficieTerra(it->x)) {
                explosoes.push_back({it->x, cfg::superficieTerra(it->x), 0, m.largura / 70.0, true});   // impacto na Terra
                it = asteroides.erase(it);
                if (perderVida(ev)) return ev;
            } else if (it->x < -80 || it->x > cfg::largura + 80) {
                it = asteroides.erase(it);   // disparado na diagonal e saiu pelo lado
            } else {
                ++it;
            }
        }
        // 8) Apaga os tiros que sairam da tela e as explosoes que terminaram
        tiros.erase(remove_if(tiros.begin(), tiros.end(), [](const Laser& t) { return t.y < -12 || t.x < -12 || t.x > cfg::largura + 12; }), tiros.end());
        avancarExplosoes(dt);
        return ev;
    }

    // avancarExplosoes(): anima as explosoes (tambem usado depois que a nave explode).
    void avancarExplosoes(double dt) {
        for (auto& e : explosoes) e.tempo += dt;
        explosoes.erase(remove_if(explosoes.begin(), explosoes.end(),
                                       [](const Explosao& e) { return e.terminou(); }), explosoes.end());
    }
};
