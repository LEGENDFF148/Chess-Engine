
@echo off

echo.
echo ============================================================
echo       BUILDING CHESS ENGINE NPS BENCHMARK
echo ============================================================
echo.

g++ -O3 -DNDEBUG -march=native -std=c++17 ^
benchmark_main.cpp ^
benchmark.cpp ^
engine/board.cpp ^
engine/constants.cpp ^
engine/evaluation.cpp ^
engine/fen.cpp ^
engine/game_status.cpp ^
engine/move_execution.cpp ^
engine/move_generation.cpp ^
engine/search.cpp ^
engine/transposition.cpp ^
-o nps_benchmark.exe

if %errorlevel% neq 0 (
    echo.
    echo BUILD FAILED!
    pause
    exit /b 1
)

echo.
echo BUILD SUCCESSFUL!
echo.

nps_benchmark.exe

echo.
echo BENCHMARK FINISHED
pause