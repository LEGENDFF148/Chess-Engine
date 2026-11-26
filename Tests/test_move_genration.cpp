#include "engine/board.h"
#include "engine/fen.h"
#include "engine/move_generation.h"
#include "engine/move_execution.h"
#include <iostream>
#include <cassert>

int main() {
    load_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    auto moves = genrate_all_legal(Board.WHITES_MOVE);
    std::cout << "Starting position legal move count: " << moves.size() << std::endl;
    assert(moves.size() == 20);
    std::cout << "test_move_genration PASSED!" << std::endl;
    return 0;
}
