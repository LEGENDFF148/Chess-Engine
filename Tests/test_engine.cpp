#include "engine/board.h"
#include "engine/fen.h"
#include "engine/move_execution.h"
#include "engine/game_status.h"
#include "engine/evaluation.h"
#include "engine/search.h"
#include <iostream>

int main() {
    std::cout << "Start fen: " << genrate_fen() << std::endl;
    std::cout << "Moves: " << genrate_all_legal(true).size() << std::endl;
    std::cout << "Perft 1: " << perft(1) << std::endl;
    std::cout << "Perft 2: " << perft(2) << std::endl;
    std::cout << "Perft 3: " << perft(3) << std::endl;
    auto best = find_best_move(2);
    std::cout << "Best move: (('" << best.first.from << "', '" << best.first.to << "', " 
              << (best.first.promotion == -1 ? "None" : std::to_string(best.first.promotion)) 
              << "), " << best.second << ")" << std::endl;
    return 0;
}
