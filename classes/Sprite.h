// ============================================================================
// Arquivo: Sprite.h
// O que e: uma imagem PNG com fundo transparente (nave, asteroides) e a sua
//          mascara de colisao.
// BASE facedetect: o drawImage do facedetect_extra.cpp le o PNG com IMREAD_UNCHANGED
//                  e usa o canal alfa como mascara. Aqui fazemos o mesmo, mas
//                  misturando as cores pelo alfa (as bordas ficam suaves).
// ============================================================================
#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include <opencv2/geometry/2d.hpp>   // boundingRect (no OpenCV 5 fica no modulo geometry)
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include "Colisao.h"

using namespace std;

using cv::Mat;
using cv::Point;
using cv::Rect;

class Sprite {
    Mat pixels;   // imagem com 4 canais: B, G, R e A (alfa = transparencia)
public:
    Mascara mascara;   // canal alfa, usado na colisao por pixel (Colisao.h)

    // Construtor: carrega o PNG, recorta, redimensiona e (opcional) muda a cor.
    // 'tamanho' = maior lado em px; 'tingir' = matriz de cor (asteroide resistente e chefao);
    // 'recortar' = false mantem a imagem inteira (a Terra precisa da borda transparente da atmosfera).
    Sprite(const string& arquivo, int tamanho, const Mat& tingir = Mat(), bool recortar = true) {
        // 1) IMREAD_UNCHANGED mantem o 4o canal (alfa). Sem ele o fundo transparente viraria preto.
        Mat png = cv::imread(arquivo, cv::IMREAD_UNCHANGED);
        if (png.empty() || png.channels() != 4) throw runtime_error("PNG transparente ausente: " + arquivo);
        // 2) Separa o canal alfa e acha o retangulo da parte visivel (corta as bordas vazias).
        Mat alfa;
        cv::extractChannel(png, alfa, 3);
        const Rect area = recortar ? cv::boundingRect(alfa > 96) : Rect(0, 0, png.cols, png.rows);
        // 3) Redimensiona para o tamanho pedido, mantendo a proporcao.
        const double escala = double(tamanho) / max(area.width, area.height);
        cv::resize(png(area), pixels, cv::Size(), escala, escala, cv::INTER_AREA);
        // 4) Muda a cor (so o asteroide resistente): separa os canais (split), aplica a matriz
        //    de cor no BGR (transform) e junta de novo com o alfa original (merge).
        if (!tingir.empty()) {
            vector<Mat> canais;
            cv::split(pixels, canais);
            Mat bgr;
            cv::merge(vector<Mat>{canais[0], canais[1], canais[2]}, bgr);
            cv::transform(bgr, bgr, tingir);
            vector<Mat> novo;
            cv::split(bgr, novo);
            novo.push_back(canais[3]);
            cv::merge(novo, pixels);
        }
        // 5) Copia o canal alfa para a mascara de colisao.
        mascara.largura = pixels.cols;
        mascara.altura = pixels.rows;
        mascara.alfa.resize(size_t(pixels.cols) * pixels.rows);
        for (int y = 0; y < pixels.rows; ++y)
            for (int x = 0; x < pixels.cols; ++x) mascara.alfa[size_t(y) * pixels.cols + x] = pixels.at<cv::Vec4b>(y, x)[3];
    }

    // desenhar(): desenha o PNG com transparencia, centrado em p.
    // 'brilho' (0 a 1) clareia a imagem (efeito de dano no asteroide).
    void desenhar(Mat& tela, Point p, double brilho = 0) const {
        // 1) Retangulo da imagem na tela, cortado nas bordas (a imagem pode estar meio para fora).
        const Rect base(p.x - pixels.cols / 2, p.y - pixels.rows / 2, pixels.cols, pixels.rows);
        const Rect visivel = base & Rect(0, 0, tela.cols, tela.rows);
        for (int y = visivel.y; y < visivel.br().y; ++y) {
            auto* destino = tela.ptr<cv::Vec3b>(y);                    // linha da tela (BGR)
            const auto* origem = pixels.ptr<cv::Vec4b>(y - base.y);    // linha do PNG (BGRA)
            for (int x = visivel.x; x < visivel.br().x; ++x) {
                const cv::Vec4b s = origem[x - base.x];
                for (int c = 0; c < 3; ++c) {
                    // 2) Clareia a cor se 'brilho' > 0.
                    const int cor = int(s[c] + (255 - s[c]) * brilho);
                    // 3) Mistura pelo alfa: resultado = cor * alfa + fundo * (1 - alfa).
                    //    alfa 255 = so a imagem; alfa 0 = so o fundo (transparente).
                    destino[x][c] = uchar((cor * s[3] + destino[x][c] * (255 - s[3])) / 255);
                }
            }
        }
    }
};
