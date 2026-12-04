#ifndef BOARD_H
#define BOARD_H

//IMPORTS
#include "constants.h"
#include <tuple>

struct MoveState {
    int piece;
    Move move;
    int captured;
    int captured_idx;
    bool pturn;
    int E_idx;
    int half_move;
    int full_move;
    uint8_t pcr;
    bool isEP;
    bool is_promotion;
    bool is_castling;
    int prev_eval_mg;
    int prev_eval_eg;
    int prev_eval_phase;
    uint64_t prev_white_occupancy;
    uint64_t prev_black_occupancy;
    uint64_t prv_hash;
};

struct NullMoveState {
    bool whites_move;
    int en_passant;
    uint64_t prv_hash;
    int half_move;
};

//BOARD
class board {
public:
    std::array<uint64_t, 12> bitboard;
    uint64_t WHITE_OCCUPANCY;
    uint64_t BLACK_OCCUPANCY;
    uint64_t TOTAL_OCCUPANCY;

    bool WHITES_MOVE;
    int eval_mg;
    int eval_eg;
    int eval_phase;
    bool eval_initialized;
    uint8_t CASTLING_RIGHTS;
    int8_t mailbox[64];
    uint64_t position_hash;
    int EN_PASANT;
    int HALF_MOVECOUNTER;
    int FULL_MOVECOUNTER;

    std::vector<MoveState> MOVE_HISTORY;
    std::vector<uint64_t> POSITION_HISTORY;

    board();
};

// INITIALIZATION
extern thread_local board Board;
constexpr uint64_t MASK_64 = 0xFFFFFFFFFFFFFFFFULL;

// HELP FUNCTIONS
void help_debug();
void print_board(uint64_t bb);
int sq_to_idx(const std::string& square);
std::string idx_to_sq(int idx);
uint64_t get_bit(uint64_t board, int idx);
uint64_t set_bit(uint64_t board, const std::string& square);
uint64_t clear_bit(uint64_t board, const std::string& square);
std::pair<int, uint64_t> pop_lsb(uint64_t board);
int get_piece_at_square(int idx);
uint64_t get_position_key();
void board_update_occupancyv2(int from_idx, int to_idx, int piece, int captured = -1, int c_idx = -1,int from_r=-1,int to_r = -1);
void update_occupancy();
int get_castle_idx();
void initialize_zobrist();
uint64_t calculate_hash();
#endif // BOARD_H
