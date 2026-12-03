// Star Wars - imagem PNG com fundo transparente e a sua mascara de colisao.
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
    Mat pixels;   // BGRA
public:
    Mascara mascara;

    // Recorta a area visivel do PNG e redimensiona para que o maior lado tenha 'tamanho' px.
    Sprite(const string& arquivo, int tamanho, const Mat& tingir = Mat()) {
        Mat png = cv::imread(arquivo, cv::IMREAD_UNCHANGED);
        if (png.empty() || png.channels() != 4) throw runtime_error("PNG transparente ausente: " + arquivo);
        Mat alfa;
        cv::extractChannel(png, alfa, 3);
        const Rect area = cv::boundingRect(alfa > 96);
        const double escala = double(tamanho) / max(area.width, area.height);
        cv::resize(png(area), pixels, cv::Size(), escala, escala, cv::INTER_AREA);
        if (!tingir.empty()) {   // muda a cor (usado no asteroide resistente)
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
        mascara.largura = pixels.cols;
        mascara.altura = pixels.rows;
        mascara.alfa.resize(size_t(pixels.cols) * pixels.rows);
        for (int y = 0; y < pixels.rows; ++y)
            for (int x = 0; x < pixels.cols; ++x) mascara.alfa[size_t(y) * pixels.cols + x] = pixels.at<cv::Vec4b>(y, x)[3];
    }

    // Desenha com transparencia centrado em p. 'brilho' (0..1) clareia o sprite (efeito de dano).
    void desenhar(Mat& tela, Point p, double brilho = 0) const {
        const Rect base(p.x - pixels.cols / 2, p.y - pixels.rows / 2, pixels.cols, pixels.rows);
        const Rect visivel = base & Rect(0, 0, tela.cols, tela.rows);
        for (int y = visivel.y; y < visivel.br().y; ++y) {
            auto* destino = tela.ptr<cv::Vec3b>(y);
            const auto* origem = pixels.ptr<cv::Vec4b>(y - base.y);
            for (int x = visivel.x; x < visivel.br().x; ++x) {
                const cv::Vec4b s = origem[x - base.x];
                for (int c = 0; c < 3; ++c) {
                    const int cor = int(s[c] + (255 - s[c]) * brilho);
                    destino[x][c] = uchar((cor * s[3] + destino[x][c] * (255 - s[3])) / 255);
                }
            }
        }
    }
};
