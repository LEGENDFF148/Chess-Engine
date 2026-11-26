#include "engine/board.h"
#include "engine/fen.h"
#include <iostream>
#include <cassert>

int main() {
    std::string start_fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    load_fen(start_fen);
    std::string generated = genrate_fen();
    std::cout << "Loaded FEN:    " << start_fen << std::endl;
    std::cout << "Generated FEN: " << generated << std::endl;
    assert(generated == start_fen);
    std::cout << "test_fen PASSED!" << std::endl;
    return 0;
}
