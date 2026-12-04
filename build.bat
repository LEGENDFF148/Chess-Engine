@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"

if not defined CXX if exist "C:\msys64\ucrt64\bin\g++.exe" set "CXX=C:\msys64\ucrt64\bin\g++.exe"
if not defined CXX set "CXX=g++"
if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if not defined WINDRES if exist "C:\msys64\ucrt64\bin\windres.exe" set "WINDRES=C:\msys64\ucrt64\bin\windres.exe"
if not defined WINDRES set "WINDRES=windres"

if not exist "Stockfish\src\nn-1a298aa575a0.nnue" (
    echo Stockfish NNUE network not found: Stockfish\src\nn-1a298aa575a0.nnue
    exit /b 1
)

set "ENGINE_SOURCES="
for %%F in (engine\*.cpp) do set "ENGINE_SOURCES=!ENGINE_SOURCES! %%F"
set "STOCKFISH_SOURCES=Stockfish\src\attacks.cpp Stockfish\src\benchmark.cpp Stockfish\src\bitboard.cpp Stockfish\src\evaluate.cpp Stockfish\src\memory.cpp Stockfish\src\misc.cpp Stockfish\src\movegen.cpp Stockfish\src\movepick.cpp Stockfish\src\position.cpp Stockfish\src\score.cpp Stockfish\src\search.cpp Stockfish\src\thread.cpp Stockfish\src\timeman.cpp Stockfish\src\tt.cpp Stockfish\src\tune.cpp Stockfish\src\uci.cpp Stockfish\src\ucioption.cpp Stockfish\src\syzygy\tbprobe.cpp Stockfish\src\nnue\nnue_accumulator.cpp Stockfish\src\nnue\nnue_misc.cpp Stockfish\src\nnue\network.cpp Stockfish\src\nnue\features\half_ka_v2_hm.cpp Stockfish\src\nnue\features\full_threats.cpp Stockfish\src\nnue\features\pp_3wide.cpp Stockfish\src\engine.cpp"

echo Building chess_engine_v6_embedded.exe...
%WINDRES% engine.manifest.rc -O coff -o engine.manifest.o
if errorlevel 1 exit /b 1

%CXX% -O3 -DNDEBUG -march=native -mtune=native -flto -static -std=c++17 -Wall -Wextra -DUSE_SSE2 -Wa,-IStockfish/src -I. -Iengine -IStockfish\src -o chess_engine_v6_embedded.exe main.cpp !ENGINE_SOURCES! !STOCKFISH_SOURCES! engine.manifest.o
if errorlevel 1 exit /b 1

echo Build successful: chess_engine_v6_embedded.exe
pause
exit /b 0
