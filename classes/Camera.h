// ============================================================================
// Arquivo: Camera.h
// O que e: a webcam (OpenCV cv::VideoCapture). E o 'capture' do facedetect do professor.
// Como funciona: abre a camera 0 (a padrao do computador) em 640x480. A tecla C
//                troca para a proxima camera que funcionar (ex.: webcam USB = camera 1).
// ============================================================================
#pragma once
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

class Camera {
    cv::VideoCapture captura;   // a webcam (no professor: VideoCapture capture)
    int numero = 0;             // qual camera esta em uso (0, 1, 2 ou 3)

public:
    // abrir(): abre a camera atual (se ja estiver aberta, nao faz nada). Retorna true se abriu.
    bool abrir() {
        if (captura.isOpened()) return true;
        if (!captura.open(numero, cv::CAP_DSHOW) && !captura.open(numero)) return false;
        captura.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        captura.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
        return true;
    }

    // aberta(): a webcam esta funcionando?
    bool aberta() const { return captura.isOpened(); }

    // indice(): numero da camera em uso (mostrado no menu).
    int indice() const { return numero; }

    // ler(): tira uma foto da webcam (no professor: capture >> frame). Retorna false se falhar.
    bool ler(cv::Mat& quadro) { return captura.isOpened() && captura.read(quadro) && !quadro.empty(); }

    // trocar(): fecha a camera atual e procura a proxima que abra E mande imagem (testa 0 a 3).
    // Se nenhuma outra funcionar, volta para a anterior. Retorna o numero da camera em uso.
    int trocar() {
        const int anterior = numero;
        captura.release();
        for (int passo = 1; passo <= 4; ++passo) {
            numero = (anterior + passo) % 4;
            cv::Mat teste;
            if (abrir() && ler(teste)) return numero;   // abriu e mandou imagem: achou
            captura.release();
        }
        numero = anterior;
        abrir();
        return numero;
    }
};
