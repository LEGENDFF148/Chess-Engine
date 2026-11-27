//IMPORTS
#include "move_execution.h"
#include <iostream>
#include <cmath>

//HELPFUNCTION
std::map<int, uint64_t> get_enemy_bitmask(bool is_white) {
    uint64_t king = is_white ? Board.bitboard[WK] : Board.bitboard[BK];
    
    if (!king) {
        return {};
    }
    
    uint64_t own_occupancy = is_white ? Board.WHITE_OCCUPANCY : Board.BLACK_OCCUPANCY;
    int e_bishop = is_white ? BB : WB;
    int e_rook = is_white ? BR : WR;
    int e_queen = is_white ? BQ : WQ;
    
    int k_idx = __builtin_ctzll(king);
    int rank = k_idx >> 3;
    int file = k_idx & 7;
    std::map<int, uint64_t> pinned;
    
    for (const auto& dir : QUEEN_DIRECTIONS) {
        int dr = dir.first;
        int df = dir.second;
        int candidate = -1;
        int new_r = rank + dr;
        int new_f = file + df;
        uint64_t pin_ray = 0;
        while (0 <= new_r && new_r < 8 && 0 <= new_f && new_f < 8) {
            int idx = (new_r << 3) + new_f;
            uint64_t bit = 1ULL << idx;
            pin_ray |= bit;
            if (Board.TOTAL_OCCUPANCY & bit) {
                if (candidate == -1) {
                    if (own_occupancy & bit) {
                        candidate = idx;
                    } else {
                        break;
                    }
                } else {
                    int piece = get_piece_at_square(index_to_square(idx));
                    if (piece == -1) {
                        break;
                    }
                    bool valid_attacker = false;
                    if (dr == 0 || df == 0) {
                        valid_attacker = (piece == e_rook || piece == e_queen);
                    } else {
                        valid_attacker = (piece == e_bishop || piece == e_queen);
                    }
                    if (valid_attacker) {
                        pinned[candidate] = pin_ray;
                    }
                    break;
                }
            }
            new_r += dr;
            new_f += df;
        }
    }
    return pinned;
}

//FUNCTIONS
bool make_move(const std::string& fromsq, const std::string& tosq, bool is_white, int promotion, bool validate) {
    if (Board.WHITES_MOVE != is_white) {
        return false;
    }
    if (validate && !is_pseudolegal(fromsq, tosq, is_white)) {
        return false;
    }
    int piece = get_piece_at_square(fromsq);
    int captured = get_piece_at_square(tosq);
    std::string captured_square = tosq;
    
    std::string prv_ep = Board.EN_PASANT;
    bool prv_turn = Board.WHITES_MOVE;
    char promotion_rank = is_white ? '8' : '1';
    
    bool is_promotion = (
        (piece == WP || piece == BP) &&
        tosq[1] == promotion_rank
    );
    
    if (is_promotion) {
        bool allowed = is_white ? (promotion == WN || promotion == WB || promotion == WR || promotion == WQ)
                                : (promotion == BN || promotion == BB || promotion == BR || promotion == BQ);
        if (!allowed) {
            return false;
        }
    } else if (promotion != -1) {
        return false;
    }
        
    bool is_en_passant = (
        (piece == WP || piece == BP) &&
        tosq == prv_ep &&
        !tosq.empty() &&
        captured == -1
    );
    
    int fromidx = square_to_index(fromsq);
    int toidx = square_to_index(tosq);
    
    if (is_en_passant) {
        captured_square = index_to_square(piece == WP ? toidx - 8 : toidx + 8);
        captured = get_piece_at_square(captured_square);
        if (captured != (piece == WP ? BP : WP)) {
            return false;
        }
    }

    int king = WK;
    int rook = WR;
    int o_rook = BR;
    int r1_home=0;
    int r2_home=7;
    int f_pos_r1=3;
    int f_pos_r2=5;
    int o_r1_home=56;
    int o_r2_home=63;
    std::array<int, 2> castle = is_white
    ? std::array<int, 2>{0, 1}
    : std::array<int, 2>{2, 3};
    if(!is_white){
        king =BK;
        rook = BR;
        o_rook = WR;
        r1_home=56;
        r2_home=63;
        f_pos_r1=59;
        f_pos_r2=61;
        o_r1_home=0;
        o_r2_home=7;
    }
    bool is_castling=(piece == king && abs(fromidx - toidx) == 2);

    std::string new_ep = "";
    if (piece == WP || piece == BP) {
        if (std::abs(fromidx - toidx) == 16) {
            new_ep = index_to_square(piece == WP ? fromidx + 8 : fromidx - 8);
        }
    }

    MoveState move_state;
    move_state.piece = piece;
    move_state.from = fromsq;
    move_state.to = tosq;
    move_state.captured = captured;
    move_state.captured_square = captured_square;
    move_state.pturn = prv_turn;
    move_state.Esq = prv_ep;
    move_state.half_move = Board.HALF_MOVECOUNTER;
    move_state.full_move = Board.FULL_MOVECOUNTER;
    move_state.pcr = Board.CASTLING_RIGHTS;
    move_state.isEP = is_en_passant;
    move_state.is_promotion = is_promotion;
    move_state.promotion = promotion;
    move_state.prev_white_occupancy = Board.WHITE_OCCUPANCY;
    move_state.prev_black_occupancy = Board.BLACK_OCCUPANCY;
    move_state.is_castling=is_castling;
    Board.MOVE_HISTORY.push_back(move_state);
    
    Board.bitboard[piece] = clear_bit(Board.bitboard[piece], fromsq);
    if (captured != -1) {
        Board.bitboard[captured] = clear_bit(Board.bitboard[captured], captured_square);
    }

    if (piece == WP || piece == BP || captured != -1) {
        Board.HALF_MOVECOUNTER = 0;
    } else {
        Board.HALF_MOVECOUNTER += 1;
    }

    if(piece==king){
        Board.CASTLING_RIGHTS[castle[0]]=false;
        Board.CASTLING_RIGHTS[castle[1]]=false;
    }
    if (piece==rook){
        if(fromidx==r1_home){
            Board.CASTLING_RIGHTS[castle[1]]=false;
        }else if (fromidx==r2_home){
            Board.CASTLING_RIGHTS[castle[0]]=false;
        }
    }
    if(captured==o_rook){
        if(toidx==o_r1_home){
            Board.CASTLING_RIGHTS[(castle[1]+2)%4]=false;
        }else if (toidx==o_r2_home){
            Board.CASTLING_RIGHTS[(castle[0]+2)%4]=false;
        }
    }
    if(piece!=king){
        if (is_promotion) {
            Board.bitboard[promotion] = set_bit(Board.bitboard[promotion], tosq);
        } else {
            Board.bitboard[piece] = set_bit(Board.bitboard[piece], tosq);
        }
    }else{
        Board.bitboard[piece] = set_bit(Board.bitboard[piece], tosq);
        if(abs(fromidx-toidx)==2){
            if(toidx-fromidx==2){
                Board.bitboard[rook] &= ~(1ULL << r2_home);
                Board.bitboard[rook] |= (1ULL << f_pos_r2);
            }else {
                Board.bitboard[rook] &= ~(1ULL << r1_home);
                Board.bitboard[rook] |= (1ULL << f_pos_r1);
            }
        }
    }

    Board.EN_PASANT = new_ep;
    Board.WHITES_MOVE = !Board.WHITES_MOVE;
    
    if (!is_white) {
        Board.FULL_MOVECOUNTER += 1;
    }
    
    if (is_castling){
        if(toidx - fromidx == 2){
            board_update_occupancyv2(fromsq, tosq, piece, captured, captured_square,r2_home,f_pos_r2);
        }else{
            board_update_occupancyv2(fromsq, tosq, piece, captured, captured_square,r1_home,f_pos_r1);
        }
    }else{
        board_update_occupancyv2(fromsq, tosq, piece, captured, captured_square);
    }
    
    Board.POSITION_HISTORY.push_back(get_position_key());
    return true;
}

bool undo_move() {
    if (Board.MOVE_HISTORY.empty()) {
        return false;
    }
    
    MoveState prv_state = Board.MOVE_HISTORY.back();
    Board.MOVE_HISTORY.pop_back();
    int piece = prv_state.piece;
    std::string fromsq = prv_state.from;
    std::string tosq = prv_state.to;
    int captured = prv_state.captured;
    int promotion = prv_state.promotion;
    bool is_promotion = prv_state.is_promotion;
    std::string captured_sq = prv_state.captured_square;
    bool is_castling = prv_state.is_castling;
    
    if (is_castling) {
    bool is_white = (piece == WK);
    int rook_from, rook_to;
    int shift = is_white ? 0 : 56;
        if (square_to_index(tosq) > square_to_index(fromsq)) {
            rook_from = 5 + shift;
            rook_to = 7 + shift;
        } else {
            rook_from = 3 + shift;
            rook_to = shift;
        }
        int rook = is_white ? WR : BR;
        Board.bitboard[rook] = clear_bit(
            Board.bitboard[rook], index_to_square(rook_from)
            );
        Board.bitboard[rook] = set_bit(
            Board.bitboard[rook], index_to_square(rook_to)
        );
    }

    if (is_promotion) {
        Board.bitboard[promotion] = clear_bit(Board.bitboard[promotion], tosq);
    } else {
        Board.bitboard[piece] = clear_bit(Board.bitboard[piece], tosq);
    }
    
    Board.bitboard[piece] = set_bit(Board.bitboard[piece], fromsq);
    
    if (captured != -1) {
        Board.bitboard[captured] = set_bit(Board.bitboard[captured], captured_sq);
    }
    
    Board.EN_PASANT = prv_state.Esq;
    Board.WHITES_MOVE = prv_state.pturn;
    Board.CASTLING_RIGHTS = prv_state.pcr;
    Board.HALF_MOVECOUNTER = prv_state.half_move;
    Board.FULL_MOVECOUNTER = prv_state.full_move;
    Board.WHITE_OCCUPANCY = prv_state.prev_white_occupancy;
    Board.BLACK_OCCUPANCY = prv_state.prev_black_occupancy;
    Board.TOTAL_OCCUPANCY =Board.WHITE_OCCUPANCY | Board.BLACK_OCCUPANCY;
    Board.POSITION_HISTORY.pop_back();
    return true;
}

void make_null_move(NullMoveState &state){
    state.whites_move=Board.WHITES_MOVE;
    state.en_passant=Board.EN_PASANT;
    Board.WHITES_MOVE=!Board.WHITES_MOVE;
    Board.EN_PASANT="";
}

void undo_null_move(const NullMoveState &state){
    Board.WHITES_MOVE=state.whites_move;
    Board.EN_PASANT=state.en_passant;
}

bool is_legal(const std::string& fromsq, const std::string& tosq, bool is_white, int promotion, bool validate) {
    if (validate && !is_pseudolegal(fromsq, tosq, is_white)) {
        return false;
    }
    if (!make_move(fromsq, tosq, is_white, promotion, false)) {
        return false;
    }
    uint64_t attack = attacks(!is_white);
    uint64_t king = is_white ? Board.bitboard[WK] : Board.bitboard[BK];
    bool illegal = bool(king & attack);
    undo_move();
    return !illegal;
}

std::vector<Move> genrate_all_legal(bool is_white) {
    std::vector<int> piece_list = is_white ? std::vector<int>{WP, WN, WB, WR, WQ, WK}
                                            : std::vector<int>{BP, BN, BB, BR, BQ, BK};
        
    char promotion_rank = is_white ? '8' : '1';
    std::vector<int> allowed = is_white ? std::vector<int>{WN, WB, WR, WQ}
                                        : std::vector<int>{BN, BB, BR, BQ};
    int promotion_piece = is_white ? WP : BP;
    int king = is_white ? WK : BK;
    uint64_t king_board = Board.bitboard[king];
    bool checked = bool(king_board & attacks(!is_white));
    
    std::map<int, uint64_t> pinned = get_enemy_bitmask(is_white);
    
    std::vector<Move> legal_moves;
    for (int piece : piece_list) {
        uint64_t piece_board = Board.bitboard[piece];
        auto piece_genrator = MOVE_GENERATORS[piece];
        while (piece_board) {
            int fromidx;
            std::tie(fromidx, piece_board) = pop_lsb(piece_board);
            std::string fromsq = index_to_square(fromidx);
            uint64_t moves = piece_genrator(fromidx, is_white);
            while (moves) {
                int to_idx;
                std::tie(to_idx, moves) = pop_lsb(moves);
                std::string tosq = index_to_square(to_idx);
                
                if (pinned.find(fromidx) != pinned.end()) {
                    if (!(pinned[fromidx] & (1ULL << to_idx))) {
                        continue;
                    }
                }
                
                bool is_en_pasant = (
                    (piece == WP || piece == BP) &&
                    Board.EN_PASANT == tosq &&
                    !tosq.empty()
                );
                
                bool is_promotion = (
                    piece == promotion_piece &&
                    tosq[1] == promotion_rank
                );
                
                bool must = (
                    piece == king ||
                    checked ||
                    is_en_pasant
                );
                if (must) {
                    if (!is_legal(fromsq, tosq, is_white, -1, false)) {
                        continue;
                    }
                }
                if (is_promotion) {
                    for (int promotion : allowed) {
                        legal_moves.push_back(Move(fromsq, tosq, promotion));
                    }
                } else {
                    legal_moves.push_back(Move(fromsq, tosq, -1));
                }
            }
        }
    }
    
    return legal_moves;
}

std::vector<Move> genrate_all_captures(bool is_white){
    std::vector<Move> captures;
    std::vector<Move> moves=genrate_all_legal(is_white);
    for(const auto& m : moves){
        int captured = get_piece_at_square(m.to);
        if(captured!=-1 || Board.EN_PASANT==m.to){
            captures.push_back(m);
        }
    }
    return captures;
}

long long perft(int depth) {
    if (depth == 0) {
        return 1;
    }
    long long nodes = 0;
    std::vector<Move> moves = genrate_all_legal(Board.WHITES_MOVE);
    for (const auto& m : moves) {
        make_move(m.from, m.to, Board.WHITES_MOVE, m.promotion, false);
        nodes += perft(depth - 1);
        undo_move();
    }
    return nodes;
}

// void debug_move_generation(bool is_white) {
//     int king_piece = is_white ? WK : BK;

//     uint64_t king_board = Board.bitboard[king_piece];
//     uint64_t enemy_attacks = attacks(!is_white);
//     bool checked = bool(king_board & enemy_attacks);

//     std::map<int, uint64_t> pinned = get_enemy_bitmask(is_white);

//     std::cout << "\n========== MOVE GENERATION DEBUG ==========" << std::endl;

//     std::cout << "King in check: " << (checked ? "True" : "False") << std::endl;
//     std::cout << "Pinned count: " << pinned.size() << std::endl;

//     std::vector<int> piece_list = is_white ? std::vector<int>{WP, WN, WB, WR, WQ, WK}
//                                             : std::vector<int>{BP, BN, BB, BR, BQ, BK};

//     int pseudo_count = 0;

//     for (int piece : piece_list) {
//         uint64_t board = Board.bitboard[piece];
//         auto generator = MOVE_GENERATORS[piece];

//         while (board) {
//             int fromidx;
//             std::tie(fromidx, board) = pop_lsb(board);
//             uint64_t moves = generator(fromidx, is_white);

//             while (moves) {
//                 int to_idx;
//                 std::tie(to_idx, moves) = pop_lsb(moves);
//                 pseudo_count += 1;
//             }
//         }
//     }

//     std::cout << "Total pseudo-legal moves: " << pseudo_count << std::endl;

//     auto legal = genrate_all_legal(is_white);

//     std::cout << "Total generated legal moves: " << legal.size() << std::endl;
//     std::cout << "===========================================" << std::endl;
// }
