//IMPORTS
#include "board.h"
#include <iostream>
#include <cmath>

// HELP FUNCTIONS
void help_debug() {
    for (int i = 0; i < 12; ++i) {
        std::cout << PIECE_NAMES[i] << ":" << std::endl;
        print_bitboard(Board.bitboard[i]);
    }
    std::cout << std::endl;

    std::cout << "WHITE_OCCUPANCY:" << std::endl;
    print_bitboard(Board.WHITE_OCCUPANCY);
    std::cout << "BLACK_OCCUPANCY:" << std::endl;
    print_bitboard(Board.BLACK_OCCUPANCY);
    std::cout << "TOTAL_OCCUPANCY:" << std::endl;
    print_bitboard(Board.TOTAL_OCCUPANCY);
}

void print_bitboard(uint64_t bb) {
    for (int rank = 7; rank >= 0; --rank) {
        for (int file = 0; file < 8; ++file) {
            int square = rank * 8 + file;
            std::cout << ((bb & (1ULL << square)) ? "1" : "0") << " ";
        }
        std::cout << std::endl;
    }
}

int square_to_index(const std::string& square) {
    int file = files.find(square[0]);
    int rank = ranks.find(square[1]);
    return rank * 8 + file;
}

std::string index_to_square(int index) {
    int row = index / 8;
    int col = index % 8;
    std::string s = "";
    s += files[col];
    s += ranks[row];
    return s;
}

uint64_t get_bit(uint64_t board, int index) {
    return (board >> index) & 1ULL;
}

uint64_t set_bit(uint64_t board, const std::string& square) {
    int index = square_to_index(square);
    return (board | (1ULL << index)) & MASK_64;
}

uint64_t clear_bit(uint64_t board, const std::string& square) {
    int index = square_to_index(square);
    return (board & ~(1ULL << index)) & MASK_64;
}

std::pair<int, uint64_t> pop_lsb(uint64_t board) {
    if (board == 0) {
        return {0, 0};
    }
    int lsb_index = __builtin_ctzll(board);
    board &= ~(1ULL << lsb_index) & MASK_64;
    return {lsb_index, board};
}

int get_piece_at_square(const std::string& square) {
    int index = square_to_index(square);
    for (int piece = 0; piece < 12; ++piece) {
        if (get_bit(Board.bitboard[piece], index)) {
            return piece;
        }
    }
    return -1; // None
}

PositionKey get_position_key() {
    PositionKey key;
    key.bitboard = Board.bitboard;
    key.WHITES_MOVE = Board.WHITES_MOVE;
    for (int i = 0; i < 4; ++i) {
        key.CASTLING_RIGHTS[i] = Board.CASTLING_RIGHTS[i];
    }
    key.EN_PASANT = Board.EN_PASANT;
    return key;
}

void board_update_occupancyv2(const std::string& fromsq, const std::string& tosq, int piece, int captured, const std::string& captured_square,int from_r,int to_r) {
    uint64_t from_mask = 1ULL << square_to_index(fromsq);
    uint64_t to_mask = 1ULL << square_to_index(tosq);
    if (piece <= WK) {
        Board.WHITE_OCCUPANCY &= ~from_mask;
        if (captured != -1) {
            Board.BLACK_OCCUPANCY &= ~(1ULL << square_to_index(captured_square));
        }
        Board.WHITE_OCCUPANCY |= to_mask;
    } else {
        Board.BLACK_OCCUPANCY &= ~from_mask;
        if (captured != -1) {
            Board.WHITE_OCCUPANCY &= ~(1ULL << square_to_index(captured_square));
        }
        Board.BLACK_OCCUPANCY |= to_mask;
    }

    if(from_r!=-1 && to_r!=-1){
        uint64_t from_r_mask=(1ULL<<from_r);
        uint64_t to_r_mask=(1ULL<<to_r);
        if(from_r<WK){
            Board.WHITE_OCCUPANCY &= ~from_r_mask;
            Board.WHITE_OCCUPANCY |= to_r_mask;
        }else{
            Board.BLACK_OCCUPANCY &= ~from_r_mask;
            Board.BLACK_OCCUPANCY |= to_r_mask;
        }
    }

    Board.TOTAL_OCCUPANCY = Board.BLACK_OCCUPANCY | Board.WHITE_OCCUPANCY;
}

void update_occupancy() {
    uint64_t WHITE_OCCUPANCY = 0;
    uint64_t BLACK_OCCUPANCY = 0;
    for (int piece = WP; piece <= WK; ++piece) {
        WHITE_OCCUPANCY |= Board.bitboard[piece];
    }
    for (int piece = BP; piece <= BK; ++piece) {
        BLACK_OCCUPANCY |= Board.bitboard[piece];
    }
    Board.BLACK_OCCUPANCY = BLACK_OCCUPANCY & MASK_64;
    Board.WHITE_OCCUPANCY = WHITE_OCCUPANCY & MASK_64;
    Board.TOTAL_OCCUPANCY = (BLACK_OCCUPANCY | WHITE_OCCUPANCY) & MASK_64;
}

//BOARD
board::board() {
    bitboard.fill(0);
    bitboard[WP] = 0x000000000000FF00ULL;
    bitboard[WN] = 0x0000000000000042ULL;
    bitboard[WB] = 0x0000000000000024ULL;
    bitboard[WR] = 0x0000000000000081ULL;
    bitboard[WQ] = 0x0000000000000008ULL;
    bitboard[WK] = 0x0000000000000010ULL;
    bitboard[BP] = 0x00FF000000000000ULL;
    bitboard[BN] = 0x4200000000000000ULL;
    bitboard[BB] = 0x2400000000000000ULL;
    bitboard[BR] = 0x8100000000000000ULL;
    bitboard[BQ] = 0x0800000000000000ULL;
    bitboard[BK] = 0x1000000000000000ULL;
    
    WHITE_OCCUPANCY = bitboard[WP] | bitboard[WN] | bitboard[WB] | bitboard[WR] | bitboard[WQ] | bitboard[WK];
    BLACK_OCCUPANCY = bitboard[BP] | bitboard[BN] | bitboard[BB] | bitboard[BR] | bitboard[BQ] | bitboard[BK];
    TOTAL_OCCUPANCY = WHITE_OCCUPANCY | BLACK_OCCUPANCY;
    
    WHITES_MOVE = true;
    CASTLING_RIGHTS = {true, true, true, true};
    EN_PASANT = "";
    HALF_MOVECOUNTER = 0;
    FULL_MOVECOUNTER = 1;
    
    MOVE_HISTORY.clear();
    POSITION_HISTORY.clear();
}

//INITIALIZATION
board Board;

namespace {
    struct AutoInit {
        AutoInit() {
            update_occupancy();
            Board.POSITION_HISTORY.push_back(get_position_key());
        }
    } auto_init;
}
