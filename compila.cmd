@echo off
rem Compila o Star Wars pelo terminal do Windows (botao direito na pasta > Abrir no Terminal).
rem Uso:   .\compila   e depois   .\StarWars
cd /d "%~dp0"
set PATH=C:\msys64\ucrt64\bin;%PATH%
g++ -std=c++17 -O2 -Wall -Wextra -IC:/msys64/ucrt64/include/opencv5 -IC:/msys64/ucrt64/include main/main.cpp -LC:/msys64/ucrt64/lib -lopencv_xobjdetect -lopencv_videoio -lopencv_imgcodecs -lopencv_geometry -lopencv_imgproc -lopencv_core -lSDL2 -o StarWars.exe
if %errorlevel%==0 echo Compilado! Agora rode: .\StarWars
