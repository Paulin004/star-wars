// Star Wars - deteccao do rosto pela webcam.
// Base: facedetect_simple.cpp do professor (pasta faceDetect).
#pragma once
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>
#include <opencv2/imgproc.hpp>
#include <opencv2/xobjdetect.hpp>

using namespace std;

using cv::Mat;
using cv::Rect;
using cv::Scalar;

class Detector {
    cv::CascadeClassifier cascata;
public:
    Mat previa;          // imagem reduzida e espelhada (320 x 240)
    Rect rosto;          // ultimo rosto, em coordenadas da previa
    double centro = 0.5; // centro do rosto: 0 = esquerda, 1 = direita

    explicit Detector(const string& xml) {
        if (!cascata.load(xml)) throw runtime_error("Classificador facial ausente: " + xml);
    }
    // Mesmos passos de detectAndDraw do professor: reduz pela metade, espelha, cinza, equaliza, detecta.
    bool ler(const Mat& quadro) {
        if (quadro.empty()) return false;
        cv::resize(quadro, previa, cv::Size(), 0.5, 0.5, cv::INTER_LINEAR_EXACT);
        cv::flip(previa, previa, 1);
        Mat cinza;
        cv::cvtColor(previa, cinza, cv::COLOR_BGR2GRAY);
        cv::equalizeHist(cinza, cinza);
        vector<Rect> rostos;
        cascata.detectMultiScale(cinza, rostos, 1.3, 2, cv::CASCADE_SCALE_IMAGE, cv::Size(40, 40));
        if (rostos.empty()) return false;
        rosto = *max_element(rostos.begin(), rostos.end(), [](const Rect& a, const Rect& b) { return a.area() < b.area(); });
        centro = (rosto.x + rosto.width * 0.5) / previa.cols;
        cv::rectangle(previa, rosto, Scalar(95, 230, 120), 2);
        return true;
    }
};
