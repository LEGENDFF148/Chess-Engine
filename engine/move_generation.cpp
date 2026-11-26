//IMPORTS
#include "move_generation.h"

//HELP_FUNCTION
uint64_t pseudomove_sliding(int sq_index, const std::vector<std::pair<int, int>>& directions, bool is_white) {
    uint64_t moves = 0;
    uint64_t enemy = is_white ? Board.BLACK_OCCUPANCY : Board.WHITE_OCCUPANCY;
    uint64_t own = is_white ? Board.WHITE_OCCUPANCY : Board.BLACK_OCCUPANCY;
    int file = sq_index & 7;
    int rank = sq_index >> 3;
    for (const auto& dir : directions) {
        int new_r = rank + dir.first;
        int new_f = file + dir.second;
        while (0 <= new_r && new_r < 8 && 0 <= new_f && new_f < 8) {
            int index = (new_r * 8) + new_f;
            uint64_t bit = 1ULL << index;
            if (own & bit) {
                break;
            }
            moves |= bit & MASK_64;
            if (enemy & bit) {
                break;
            }
            new_r += dir.first;
            new_f += dir.second;
        }
    }
    return moves;
}

uint64_t pseudomove_attack(int sq_idx, const std::vector<std::pair<int, int>>& directions) {
    uint64_t moves = 0;
    uint64_t own = Board.TOTAL_OCCUPANCY;
    int rank = sq_idx >> 3;
    int file = sq_idx & 7;
    for (const auto& dir : directions) {
        int new_r = rank + dir.first;
        int new_f = file + dir.second;
        while (0 <= new_r && new_r < 8 && 0 <= new_f && new_f < 8) {
            int index = (new_r * 8) + new_f;
            uint64_t bit = 1ULL << index;
            moves |= bit & MASK_64;
            if (own & bit) {
                break;
            }
            new_r += dir.first;
            new_f += dir.second;
        }
    }
    return moves;
}

//FUNCTIONS
uint64_t pseudomove_knight(int sq_idx, bool is_white) {
    int OFFSET_KNIGHT[8][2] = {{2, -1}, {2, 1}, {1, 2}, {1, -2}, {-1, 2}, {-1, -2}, {-2, 1}, {-2, -1}};
    uint64_t moves = 0;
    int rank = sq_idx >> 3;
    int file = sq_idx & 7;
    for (int i = 0; i < 8; ++i) {
        int new_rank = rank + OFFSET_KNIGHT[i][0];
        int new_file = file + OFFSET_KNIGHT[i][1];
        if (0 <= new_rank && new_rank < 8 && 0 <= new_file && new_file < 8) {
            if (is_white) {
                if (get_bit(Board.WHITE_OCCUPANCY, new_rank * 8 + new_file)) {
                    continue;
                }
            } else {
                if (get_bit(Board.BLACK_OCCUPANCY, new_rank * 8 + new_file)) {
                    continue;
                }
            }
            int new_index = new_rank * 8 + new_file;
            moves |= (1ULL << new_index);
        }
    }
    return moves & MASK_64;
}

uint64_t pseudomove_king(int sq_idx, bool is_white) {
    int OFFSET_KING[8][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    uint64_t moves = 0;
    int rank = sq_idx >> 3;
    int file = sq_idx & 7;
    uint64_t own_occupancy = is_white ? Board.WHITE_OCCUPANCY:Board.BLACK_OCCUPANCY;
    for (int i = 0; i < 8; ++i) {
        int new_rank = rank + OFFSET_KING[i][0];
        int new_file = file + OFFSET_KING[i][1];
        int new_index = new_rank * 8 + new_file;
        if (0 <= new_rank && new_rank < 8 && 0 <= new_file && new_file < 8) {
            if (own_occupancy&(1ULL << new_index)) {
                continue;
            }
            moves |= (1ULL << new_index);
        }
    }

    int shift = is_white?0:56;
    uint64_t k_empty_sq=((1ULL<<5)|(1ULL<<6))<<shift;
    uint64_t k_attack_sq=((1ULL<<4)|(1ULL<<5)|(1ULL<<6))<<shift;
    uint64_t q_empty_sq=((1ULL<<1)|(1ULL<<2)|(1ULL<<3))<<shift;
    uint64_t q_attack_sq=((1ULL<<2)|(1ULL<<3)|(1ULL<<4))<<shift;
    uint64_t k_dest=(1ULL<<6)<<shift;
    uint64_t q_dest=(1ULL<<2)<<shift;
    uint64_t attack_mask= attacks(!is_white);
    uint64_t r1_home=1ULL<<(shift);
    uint64_t r2_home=1ULL<<(7+shift);
    bool k_side=Board.bitboard[is_white?WR:BR] & r2_home;
    bool q_side=Board.bitboard[is_white?WR:BR] & r1_home;
    std::array<int, 2> castle = is_white
    ? std::array<int, 2>{0, 1}
    : std::array<int, 2>{2, 3};
    if(Board.CASTLING_RIGHTS[castle[0]] && !(Board.TOTAL_OCCUPANCY & k_empty_sq) && !(k_attack_sq & attack_mask) && k_side){
        moves|=(k_dest);
    }
    if(Board.CASTLING_RIGHTS[castle[1]] && !(Board.TOTAL_OCCUPANCY & q_empty_sq) && !(q_attack_sq & attack_mask) && q_side){
        moves|=(q_dest);
    }

    return moves & MASK_64;
}

uint64_t pseudomove_rook(int sq_idx, bool is_white) {
    uint64_t moves = pseudomove_sliding(sq_idx, ROOK_DIRECTIONS, is_white);
    return moves & MASK_64;
}

uint64_t pseudomove_bishop(int sq_idx, bool is_white) {
    uint64_t moves = pseudomove_sliding(sq_idx, BISHOP_DIRECTIONS, is_white);
    return moves & MASK_64;
}

uint64_t pseudomove_queen(int sq_idx, bool is_white) {
    uint64_t moves = pseudomove_sliding(sq_idx, QUEEN_DIRECTIONS, is_white);
    return moves & MASK_64;
}

uint64_t pseudomove_pawn(int sq_idx, bool is_white) {
    uint64_t moves = 0;
    int OFFSET_PAWN = is_white ? 1 : -1;
    uint64_t enemy = is_white ? Board.BLACK_OCCUPANCY : Board.WHITE_OCCUPANCY;
    int rank = sq_idx >> 3;
    int file = sq_idx & 7;
    int new_rank = rank + OFFSET_PAWN;
    
    if (!(0 <= new_rank && new_rank < 8)) {
        return 0;
    }
    
    int new_index = new_rank * 8 + file;
    
    if (!get_bit(Board.TOTAL_OCCUPANCY, new_index)) {
        moves |= (1ULL << new_index);
        int Starting_rank = is_white ? 1 : 6;
        int double_rank = rank + 2 * OFFSET_PAWN;
        int double_index = double_rank * 8 + file;
        if (rank == Starting_rank) {
            if (!get_bit(Board.TOTAL_OCCUPANCY, double_index)) {
                moves |= 1ULL << double_index;
            }
        }
    }
    
    int target_files[2] = {file - 1, file + 1};
    for (int i = 0; i < 2; ++i) {
        int target_file = target_files[i];
        if (!(0 <= target_file && target_file < 8)) {
            continue;
        }
        int target_idx = new_rank * 8 + target_file;
        if (get_bit(enemy, target_idx)) {
            moves |= (1ULL << target_idx);
        } else if (Board.EN_PASANT != "" && Board.EN_PASANT != "-") {
            int ep_idx = square_to_index(Board.EN_PASANT);
            if (target_idx == ep_idx) {
                moves |= (1ULL << target_idx);
            }
        }
    }
    return moves & MASK_64;
}

uint64_t attack_knight(bool is_white) {
    int OFFSET_KNIGHT[8][2] = {{2, -1}, {2, 1}, {1, 2}, {1, -2}, {-1, 2}, {-1, -2}, {-2, 1}, {-2, -1}};
    uint64_t board = is_white ? Board.bitboard[WN] : Board.bitboard[BN];
    uint64_t moves = 0;
    while (board) {
        int index;
        std::tie(index, board) = pop_lsb(board);
        int file = index % 8;
        int rank = index / 8;
        for (int i = 0; i < 8; ++i) {
            int new_rank = rank + OFFSET_KNIGHT[i][0];
            int new_file = file + OFFSET_KNIGHT[i][1];
            if (0 <= new_rank && new_rank < 8 && 0 <= new_file && new_file < 8) {
                int new_index = new_rank * 8 + new_file;
                moves |= (1ULL << new_index);
            }
        }
    }
    return moves & MASK_64;
}

uint64_t attack_king(bool is_white) {
    int OFFSET_KING[8][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    uint64_t board = is_white ? Board.bitboard[WK] : Board.bitboard[BK];
    uint64_t moves = 0;
    while (board) {
        int index;
        std::tie(index, board) = pop_lsb(board);
        for (int i = 0; i < 8; ++i) {
            int new_rank = (index / 8) + OFFSET_KING[i][0];
            int new_file = (index % 8) + OFFSET_KING[i][1];
            if (0 <= new_rank && new_rank < 8 && 0 <= new_file && new_file < 8) {
                int new_index = new_rank * 8 + new_file;
                moves |= (1ULL << new_index);
            }
        }
    }
    return moves & MASK_64;
}

uint64_t attack_rook(bool is_white) {
    uint64_t board = is_white ? Board.bitboard[WR] : Board.bitboard[BR];
    uint64_t moves = 0;
    while (board) {
        int index;
        std::tie(index, board) = pop_lsb(board);
        moves |= pseudomove_attack(index, ROOK_DIRECTIONS);
    }
    return moves & MASK_64;
}

uint64_t attack_bishop(bool is_white) {
    uint64_t board = is_white ? Board.bitboard[WB] : Board.bitboard[BB];
    uint64_t moves = 0;
    while (board) {
        int index;
        std::tie(index, board) = pop_lsb(board);
        moves |= pseudomove_attack(index, BISHOP_DIRECTIONS);
    }
    return moves & MASK_64;
}

uint64_t attack_queen(bool is_white) {
    uint64_t board = is_white ? Board.bitboard[WQ] : Board.bitboard[BQ];
    uint64_t moves = 0;
    while (board) {
        int index;
        std::tie(index, board) = pop_lsb(board);
        moves |= pseudomove_attack(index, QUEEN_DIRECTIONS);
    }
    return moves & MASK_64;
}

uint64_t attack_pawn(bool is_white) {
    uint64_t board = is_white ? Board.bitboard[WP] : Board.bitboard[BP];
    int OFFSET = is_white ? 1 : -1;
    uint64_t moves = 0;
    while (board) {
        int index;
        std::tie(index, board) = pop_lsb(board);
        int new_rank = index / 8 + OFFSET;
        if (new_rank < 0 || new_rank > 7) {
            continue;
        }
        int new_file = index % 8;
        int new_index = new_rank * 8 + new_file;
        if (new_file > 0) {
            moves |= (1ULL << (new_index - 1));
        }
        if (new_file < 7) {
            moves |= (1ULL << (new_index + 1));
        }
    }
    return moves & MASK_64;
}

MoveGenFunc MOVE_GENERATORS[12] = {
    pseudomove_pawn,
    pseudomove_knight,
    pseudomove_bishop,
    pseudomove_rook,
    pseudomove_queen,
    pseudomove_king,

    pseudomove_pawn,
    pseudomove_knight,
    pseudomove_bishop,
    pseudomove_rook,
    pseudomove_queen,
    pseudomove_king
};

bool is_pseudolegal(const std::string& fromsq, const std::string& tosq, bool is_white) {
    int piece = get_piece_at_square(fromsq);
    if (piece == -1) {
        return false;
    }
    if (Board.WHITES_MOVE != is_white) {
        return false;
    }
    int from_index = square_to_index(fromsq);
    uint64_t OCCUPANCY = is_white ? Board.WHITE_OCCUPANCY : Board.BLACK_OCCUPANCY;
    if (!get_bit(OCCUPANCY, from_index)) {
        return false;
    }
    
    int to_index = square_to_index(tosq);
    
    auto genrater = MOVE_GENERATORS[piece];
    uint64_t moves = genrater(from_index, is_white);
    if (!get_bit(moves, to_index)) {
        return false;
    }
    return true;
}

uint64_t attacks(bool is_white) {
    typedef uint64_t (*AttackGenFunc)(bool);
    AttackGenFunc ATTACK_GENERATORS[6] = {
        attack_pawn,
        attack_knight,
        attack_bishop,
        attack_rook,
        attack_queen,
        attack_king
    };
    uint64_t attacks = 0;
    for (int i = 0; i < 6; ++i) {
        auto genrator = ATTACK_GENERATORS[i];
        attacks |= genrator(is_white);
    }
    return attacks;
}
