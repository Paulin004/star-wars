// Star Wars - cores e funcoes de texto/painel usadas nas telas.
#pragma once
#include <cstdio>
#include <string>
#include <opencv2/imgproc.hpp>

using namespace std;

using cv::Mat;
using cv::Point;
using cv::Rect;
using cv::Scalar;

inline const Scalar branco(239, 244, 246), azulClaro(255, 225, 139), amarelo(90, 215, 255), laranja(150, 202, 235),
                    verde(120, 230, 95), vermelho(70, 70, 235), cinza(170, 170, 170);

inline void texto(Mat& tela, const string& s, Point p, double tamanho = 0.63, Scalar cor = branco, bool centralizar = false) {
    const int espessura = tamanho > 1 ? 2 : 1;
    if (centralizar) p.x -= cv::getTextSize(s, cv::FONT_HERSHEY_DUPLEX, tamanho, espessura, nullptr).width / 2;
    cv::putText(tela, s, p, cv::FONT_HERSHEY_DUPLEX, tamanho, cor, espessura, cv::LINE_AA);
}

inline void painel(Mat& tela, Rect r, double opacidade = 0.78) {
    r &= Rect(0, 0, tela.cols, tela.rows);
    Mat area = tela(r);
    cv::addWeighted(area, 1 - opacidade, Mat(area.size(), area.type(), Scalar(35, 22, 23)), opacidade, 0, area);
}

inline string relogio(double segundos) {
    const int s = int(segundos);
    char buf[16];
    snprintf(buf, sizeof buf, "%d:%02d", s / 60, s % 60);
    return buf;
}
