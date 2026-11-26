#ifndef BOARD_H
#define BOARD_H

//IMPORTS
#include "constants.h"
#include <tuple>

struct MoveState {
    int piece;
    std::string from;
    std::string to;
    int captured;
    std::string captured_square;
    bool pturn;
    std::string Esq;
    int half_move;
    int full_move;
    std::vector<bool> pcr;
    bool isEP;
    bool is_promotion;
    int promotion;
    bool is_castling;
    uint64_t prev_white_occupancy;
    uint64_t prev_black_occupancy;
};

struct NullMoveState {
    bool whites_move;
    std::string en_passant;
};

//BOARD
class board {
public:
    std::array<uint64_t, 12> bitboard;
    uint64_t WHITE_OCCUPANCY;
    uint64_t BLACK_OCCUPANCY;
    uint64_t TOTAL_OCCUPANCY;

    bool WHITES_MOVE;
    std::vector<bool> CASTLING_RIGHTS;
    std::string EN_PASANT;
    int HALF_MOVECOUNTER;
    int FULL_MOVECOUNTER;

    std::vector<MoveState> MOVE_HISTORY;
    std::vector<PositionKey> POSITION_HISTORY;

    board();
};

// INITIALIZATION
extern board Board;
extern int LMR_TABLE[65][257];

// HELP FUNCTIONS
void help_debug();
void print_bitboard(uint64_t bb);
int square_to_index(const std::string& square);
std::string index_to_square(int index);
uint64_t get_bit(uint64_t board, int index);
uint64_t set_bit(uint64_t board, const std::string& square);
uint64_t clear_bit(uint64_t board, const std::string& square);
std::pair<int, uint64_t> pop_lsb(uint64_t board);
int get_piece_at_square(const std::string& square);
PositionKey get_position_key();
void board_update_occupancyv2(const std::string& fromsq, const std::string& tosq, int piece, int captured = -1, const std::string& captured_square = "",int from_r=-1,int to_r = -1);
void update_occupancy();
#endif // BOARD_H
