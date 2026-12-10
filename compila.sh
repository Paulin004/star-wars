#!/usr/bin/env bash
# Compila o Star Wars (igual ao compila.sh do professor, mas para o MSYS2 no Windows).
# Uso, dentro da pasta do jogo:   ./compila.sh   e depois   ./StarWars.exe
cd "$(dirname "$0")"
g++ -std=c++17 -O2 -Wall -Wextra \
    -IC:/msys64/ucrt64/include/opencv5 -IC:/msys64/ucrt64/include \
    main/main.cpp \
    -LC:/msys64/ucrt64/lib -lopencv_xobjdetect -lopencv_videoio -lopencv_imgcodecs \
    -lopencv_geometry -lopencv_imgproc -lopencv_core -lSDL2 \
    -o StarWars.exe && echo "Compilado! Agora rode: ./StarWars.exe"
