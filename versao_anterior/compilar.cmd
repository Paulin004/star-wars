@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -O2 -Wall -Wextra -IC:/msys64/ucrt64/include/opencv5 jogo.cpp -o StarWise.exe -lopencv_xobjdetect -lopencv_videoio -lopencv_imgcodecs -lopencv_geometry -lopencv_imgproc -lopencv_core -lSDL2 -lwinmm
exit /b %errorlevel%

