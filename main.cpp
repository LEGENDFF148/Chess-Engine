//IMPORTS
#include "engine/board.h"
#include "engine/fen.h"
#include "engine/move_execution.h"
#include "engine/game_status.h"
#include "engine/uci.h"
#include "engine/evaluation.h"
#include "engine/search.h"

int main() {
    std::cout << "BUILD VERSION: 2026-11-26-01\n";
    initialize_LMR();
    uci_loop();
    return 0;
}
