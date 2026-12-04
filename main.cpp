//IMPORTS
#include "engine/board.h"
#include "engine/fen.h"
#include "engine/move_execution.h"
#include "engine/game_status.h"
#include "engine/uci.h"
#include "engine/evaluation.h"
#include "engine/search.h"
#include "engine/nnue.h"

int main() {
    initialize_LMR();
    initialize_zobrist();
    resize_tt(SEARCH_OPTIONS.hash_mb);
    Board.position_hash=calculate_hash();
    init_incr_evaluation();
    nnue_initialize();
    uci_loop();
    return 0;
}
