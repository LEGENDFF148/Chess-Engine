@echo off
echo Compiling Chess Engine C++...
g++ -O3 -DNDEBUG -march=native -std=c++17 -I. -Iengine engine/constants.cpp engine/board.cpp engine/fen.cpp engine/transposition.cpp engine/move_generation.cpp engine/move_execution.cpp engine/evaluation.cpp engine/game_status.cpp engine/search.cpp engine/uci.cpp main.cpp -o MY_neural_engine.exe
if %ERRORLEVEL% EQU 0 (
    echo Build successful! Created chess_engine.exe
    pause
) else (
    echo Build failed with error %ERRORLEVEL%
    pause
)
