// ============================================================================
// Arquivo: Detector.h
// O que e: deteccao do rosto do jogador na imagem da webcam (OpenCV + Haar cascade).
// BASE facedetect: e a funcao detectAndDraw do facedetect_simple.cpp, com os mesmos
//                  passos (scale = 2, tryflip = true, cinza, equalizeHist, detectMultiScale).
// O que mudou:
//   - escolhe o maior rosto e calcula o seu centro (0 a 1), que e o numero que move a nave;
//   - para nao perder o rosto quando a cabeca gira, usa 4 metodos, nesta ordem:
//       1) "frente":   classificador de rosto de frente (o do professor);
//       2) "perfil":   classificador de rosto de lado (haarcascade_profileface.xml),
//                      na imagem normal e espelhada (ele so conhece um lado);
//       3) "rastreio": cv::matchTemplate procura o pedaco da imagem que era o rosto,
//                      perto de onde ele estava (ate ~1 s sem nova deteccao);
//       4) "memoria":  por ate ~0,3 s mantem a ultima posicao (o jogo nao pausa por um piscar).
// ============================================================================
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
    cv::CascadeClassifier cascata;   // rosto de frente (o "cascade" do professor)
    cv::CascadeClassifier perfil;    // rosto de lado (opcional: se o .xml nao existir, nao usa)
    Mat modelo;                      // pedaco da imagem (cinza) com o ultimo rosto achado, para o rastreio
    int quadrosSemRosto = 0;         // quadros seguidos sem deteccao (frente/perfil)

    // maior(): de varios rostos, fica com o maior (o que esta mais perto da camera).
    static Rect maior(const vector<Rect>& rostos) {
        return *max_element(rostos.begin(), rostos.end(), [](const Rect& a, const Rect& b) { return a.area() < b.area(); });
    }

    // rastrear(): procura o 'modelo' numa janela 2x maior em volta do ultimo rosto.
    // cv::matchTemplate compara o modelo com cada posicao da janela; TM_CCOEFF_NORMED da uma
    // nota de -1 a 1 (1 = igual). Aceita se a melhor nota passar de 0,5.
    bool rastrear(const Mat& cinza) {
        Rect busca(rosto.x - rosto.width / 2, rosto.y - rosto.height / 2, rosto.width * 2, rosto.height * 2);
        busca &= Rect(0, 0, cinza.cols, cinza.rows);
        if (busca.width <= modelo.cols || busca.height <= modelo.rows) return false;
        Mat notas;
        cv::matchTemplate(cinza(busca), modelo, notas, cv::TM_CCOEFF_NORMED);
        double melhor = 0;
        cv::Point onde;
        cv::minMaxLoc(notas, nullptr, &melhor, nullptr, &onde);
        if (melhor < 0.5) return false;
        rosto = Rect(busca.x + onde.x, busca.y + onde.y, modelo.cols, modelo.rows);
        return true;
    }

public:
    Mat previa;          // imagem reduzida e espelhada (320 x 240)
    Rect rosto;          // ultimo rosto, em coordenadas da previa
    double centro = 0.5; // centro do rosto: 0 = esquerda, 1 = direita
    string metodo;       // como achou neste quadro: "frente", "perfil", "rastreio", "memoria" ou "" (perdeu)

    // Construtor: carrega o .xml de rosto de frente (igual ao cascade.load do professor) e, se
    // existir na mesma pasta, o de perfil.
    explicit Detector(const string& xml) {
        if (!cascata.load(xml)) throw runtime_error("Classificador facial ausente: " + xml);
        const string pasta = xml.substr(0, xml.find_last_of("/\\") + 1);
        perfil.load(pasta + "haarcascade_profileface.xml");   // se faltar, o jogo funciona sem ele
    }

    // temPerfil(): o classificador de perfil foi carregado?
    bool temPerfil() const { return !perfil.empty(); }

    // ler(): chamada a cada quadro com a foto da webcam. Retorna true se achou (ou ainda segue) o rosto.
    bool ler(const Mat& quadro) {
        if (quadro.empty()) return false;
        // 1) Reduz a foto pela metade (640x480 -> 320x240): a deteccao fica bem mais rapida.
        //    (no professor: scale = 2 -> fx = 1 / scale = 0.5)
        cv::resize(quadro, previa, cv::Size(), 0.5, 0.5, cv::INTER_LINEAR_EXACT);
        // 2) Espelha na horizontal (modo espelho): mexer a cabeca para a esquerda leva a nave para a esquerda.
        //    (no professor: if (tryflip) flip(smallFrame, smallFrame, 1))
        cv::flip(previa, previa, 1);
        // 3) Converte para tons de cinza: o classificador Haar trabalha so com claro/escuro.
        Mat cinza;
        cv::cvtColor(previa, cinza, cv::COLOR_BGR2GRAY);
        // 4) Equaliza o histograma: espalha o contraste e ajuda quando a iluminacao esta ruim.
        cv::equalizeHist(cinza, cinza);
        // 5) Rosto de FRENTE. 1.2 = quanto a busca aumenta de escala a cada passo (o professor usava 1.3;
        //    1.2 testa mais tamanhos e perde menos o rosto); 2 = deteccoes vizinhas minimas; 40x40 = menor rosto.
        vector<Rect> rostos;
        cascata.detectMultiScale(cinza, rostos, 1.2, 2, cv::CASCADE_SCALE_IMAGE, cv::Size(40, 40));
        metodo = "frente";
        // 6) Rosto de PERFIL (cabeca virada). O classificador so conhece um lado do rosto, entao
        //    procura tambem na imagem espelhada e depois "desespelha" o x do retangulo.
        if (rostos.empty() && temPerfil()) {
            metodo = "perfil";
            perfil.detectMultiScale(cinza, rostos, 1.2, 2, cv::CASCADE_SCALE_IMAGE, cv::Size(40, 40));
            if (rostos.empty()) {
                Mat espelho;
                cv::flip(cinza, espelho, 1);
                perfil.detectMultiScale(espelho, rostos, 1.2, 2, cv::CASCADE_SCALE_IMAGE, cv::Size(40, 40));
                for (Rect& r : rostos) r.x = cinza.cols - r.x - r.width;
            }
        }
        bool achou = !rostos.empty();
        if (achou) {
            // 7) Achou (de frente ou de perfil): fica com o maior e guarda o rosto como modelo para o rastreio.
            rosto = maior(rostos);
            modelo = cinza(rosto).clone();
            quadrosSemRosto = 0;
        } else if (!modelo.empty()) {
            ++quadrosSemRosto;
            // 8) RASTREIO: por ate 30 quadros (~1 s) segue o modelo com matchTemplate.
            if (quadrosSemRosto <= 30 && rastrear(cinza)) { metodo = "rastreio"; achou = true; }
            // 9) MEMORIA: por ate 8 quadros (~0,3 s) fica na ultima posicao, para nao pausar por um instante.
            else if (quadrosSemRosto <= 8) { metodo = "memoria"; achou = true; }
        }
        // 10) Perdeu de vez: o jogo pausa a partida.
        if (!achou) { metodo = ""; return false; }
        // 11) Centro horizontal do rosto de 0 (esquerda) a 1 (direita): e este numero que move a nave.
        centro = (rosto.x + rosto.width * 0.5) / previa.cols;
        // 12) Retangulo na previa: verde = frente, azul = perfil, amarelo = rastreio, cinza = memoria.
        const Scalar cor = metodo == "frente" ? Scalar(95, 230, 120) : metodo == "perfil" ? Scalar(255, 200, 80)
                         : metodo == "rastreio" ? Scalar(60, 220, 255) : Scalar(170, 170, 170);
        cv::rectangle(previa, rosto, cor, 2);
        return true;
    }
};
