// Star Wars - maior pontuacao, lida e gravada em recorde.txt.
#pragma once
#include <fstream>
#include <string>

using namespace std;

class Recorde {
    int maior = 0;
    string caminho;
public:
    explicit Recorde(string arquivo) : caminho(move(arquivo)) {
        ifstream entrada(caminho);
        int v = 0;
        if (entrada >> v && v > 0) maior = v;
    }
    int valor() const { return maior; }
    // Retorna true se superou. Se nao conseguir gravar, o jogo continua (o recorde fica so na memoria).
    bool atualizar(int pontos) {
        if (pontos <= maior) return false;
        maior = pontos;
        ofstream saida(caminho);
        if (saida) saida << maior << '\n';
        return true;
    }
};
