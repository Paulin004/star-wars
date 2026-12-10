// ============================================================================
// Arquivo: Recorde.h
// O que e: a maior pontuacao, guardada no arquivo recorde.txt (pasta do jogo).
// Como funciona: le o arquivo ao abrir o jogo (ifstream) e grava de novo
//                (ofstream) toda vez que o jogador passa do recorde.
// ============================================================================
#pragma once
#include <fstream>
#include <string>

using namespace std;

class Recorde {
    int maior = 0;      // recorde atual (fica na memoria)
    string caminho;     // caminho do recorde.txt
public:
    // Construtor: le o recorde salvo.
    explicit Recorde(string arquivo) : caminho(move(arquivo)) {
        // 1) Abre o arquivo para leitura. Se nao existir (primeira vez), o recorde fica 0.
        ifstream entrada(caminho);
        int v = 0;
        // 2) Le um numero inteiro; so aceita se a leitura deu certo e o valor e positivo.
        if (entrada >> v && v > 0) maior = v;
    }

    // valor(): recorde atual (mostrado no placar e no fim de partida).
    int valor() const { return maior; }

    // atualizar(): chamada quando os pontos mudam. Retorna true se bateu o recorde
    // (o Jogo usa isso para mostrar "NOVO RECORDE" e tocar o som).
    bool atualizar(int pontos) {
        // 1) Nao passou do recorde: nada muda.
        if (pontos <= maior) return false;
        // 2) Novo recorde: guarda na memoria...
        maior = pontos;
        // 3) ...e grava no arquivo (ofstream apaga o conteudo antigo e escreve o novo).
        //    Se nao conseguir gravar, o jogo continua (o recorde fica so na memoria).
        ofstream saida(caminho);
        if (saida) saida << maior << '\n';
        return true;
    }
};
