//IMPORTS
#include "board.h"
#include "move_generation.h"
#include <iostream>
#include <cmath>
#include <random>
#include <algorithm>

// HELP FUNCTIONS
void help_debug() {
    for (int i = 0; i < 12; ++i) {
        std::cout << PIECE_NAMES[i] << ":" << std::endl;
        print_board(Board.bitboard[i]);
    }
    std::cout << std::endl;
    std::cout << "WHITE_OCCUPANCY:" << std::endl;
    print_board(Board.WHITE_OCCUPANCY);
    std::cout << "BLACK_OCCUPANCY:" << std::endl;
    print_board(Board.BLACK_OCCUPANCY);
    std::cout << "TOTAL_OCCUPANCY:" << std::endl;
    print_board(Board.TOTAL_OCCUPANCY);
}

void print_board(uint64_t bb) {
    for (int rank = 7; rank >= 0; --rank) {
        for (int file = 0; file < 8; ++file) {
            int square = rank * 8 + file;
            std::cout << ((bb & (1ULL << square)) ? "1" : "0") << " ";
        }
        std::cout << std::endl;
    }
}

int sq_to_idx(const std::string& square) {
    if (square.size() != 2) return -1;
    int file = files.find(square[0]);
    int rank = ranks.find(square[1]);
    if (file < 0 || rank < 0) return -1;
    return rank * 8 + file;
}

std::string idx_to_sq(int idx) {
    int row = idx / 8;
    int col = idx % 8;
    std::string s = "";
    s += files[col];
    s += ranks[row];
    return s;
}

uint64_t get_bit(uint64_t board, int idx) {
    return (board >> idx) & 1ULL;
}

uint64_t set_bit(uint64_t board, const std::string& square) {
    int idx = sq_to_idx(square);
    return (board | (1ULL << idx)) & MASK_64;
}

uint64_t clear_bit(uint64_t board, const std::string& square) {
    int idx = sq_to_idx(square);
    return (board & ~(1ULL << idx)) & MASK_64;
}

std::pair<int, uint64_t> pop_lsb(uint64_t board) {
    if (board == 0) {
        return {0, 0};
    }
    int lsb_idx = __builtin_ctzll(board);
    board &= ~(1ULL << lsb_idx) & MASK_64;
    return {lsb_idx, board};
}

int get_piece_at_square(int idx) {
    if (idx < 0 || idx >= 64) return -1;
    return Board.mailbox[idx];
}

uint64_t get_position_key() {
    return Board.position_hash;
}

void board_update_occupancyv2(int from_idx, int to_idx, int piece, int captured, int c_idx,int from_r,int to_r) {
    uint64_t from_mask = 1ULL << from_idx;
    uint64_t to_mask = 1ULL << to_idx;
    if (piece <= WK) {
        Board.WHITE_OCCUPANCY &= ~from_mask;
        if (captured != -1) {
            Board.BLACK_OCCUPANCY &= ~(1ULL << c_idx);
        }
        Board.WHITE_OCCUPANCY |= to_mask;
    } else {
        Board.BLACK_OCCUPANCY &= ~from_mask;
        if (captured != -1) {
            Board.WHITE_OCCUPANCY &= ~(1ULL << c_idx);
        }
        Board.BLACK_OCCUPANCY |= to_mask;
    }

    if(from_r!=-1 && to_r!=-1){
        uint64_t from_r_mask=(1ULL<<from_r);
        uint64_t to_r_mask=(1ULL<<to_r);
        if(piece<=WK){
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
    std::fill(std::begin(mailbox), std::end(mailbox), -1);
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
    eval_mg = 0;
    eval_eg = 0;
    eval_phase = 0;
    eval_initialized = false;
    CASTLING_RIGHTS = 0x0F;
    for (int square = 0; square < 64; ++square) {
        mailbox[square] = -1;
        for (int piece = 0; piece < 12; ++piece) {
            if (bitboard[piece] & (1ULL << square)) {
                mailbox[square] = static_cast<int8_t>(piece);
                break;
            }
        }
    }
    EN_PASANT = -1;
    HALF_MOVECOUNTER = 0;
    FULL_MOVECOUNTER = 1;
    position_hash = 0;
    MOVE_HISTORY.clear();
    MOVE_HISTORY.reserve(1024);
    POSITION_HISTORY.clear();
    POSITION_HISTORY.reserve(1024);
}
int get_castle_idx(){
    return Board.CASTLING_RIGHTS & 0x0F;
}
void initialize_zobrist(){
    std::mt19937_64 rng(123456789);
    for(int i=0;i<12;i++){
        for(int j =0;j<64;j++){
            piece_key[i][j]=rng();
        }
    }
    for(int i = 0;i<16;i++){
        castle_key[i]=rng();
    }
    for(int i = 0 ;i<64;i++){
        ep_key[i]=rng();
    }
    is_white_key=rng();
}
uint64_t calculate_hash(){
    uint64_t hash = 0;
    for(int i=0;i<12;i++){
        uint64_t bb = Board.bitboard[i];
        while(bb){
            int idx;
            std::tie (idx , bb)=pop_lsb(bb);
            hash^=piece_key[i][idx];
        }
    }
    hash^=castle_key[get_castle_idx()];
    if(Board.EN_PASANT!=-1)
        hash^=ep_key[Board.EN_PASANT];
    if(!Board.WHITES_MOVE)
        hash^=is_white_key;
    return hash;
}

//INITIALIZATION
thread_local board Board;

namespace {
    struct AutoInit {
        AutoInit() {
            update_occupancy();
            Board.POSITION_HISTORY.push_back(get_position_key());
            init_attack_tables();
        }
    } auto_init;
}
