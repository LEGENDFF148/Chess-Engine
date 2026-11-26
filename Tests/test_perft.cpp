#include "engine/board.h"
#include "engine/fen.h"
#include "engine/move_execution.h"
#include <iostream>
#include <cassert>

int main() {
    load_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    std::cout << "Perft 1: " << perft(1) << " (expected 20)" << std::endl;
    std::cout << "Perft 2: " << perft(2) << " (expected 400)" << std::endl;
    std::cout << "Perft 3: " << perft(3) << " (expected 8902)" << std::endl;
    assert(perft(1) == 20);
    assert(perft(2) == 400);
    assert(perft(3) == 8902);
    std::cout << "test_perft PASSED!" << std::endl;
    return 0;
}
