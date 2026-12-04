//IMPORTS
#include "evaluation.h"
#include "game_status.h"
#include "nnue.h"
#include <algorithm>
#include <cstdlib>

namespace {
const std::array<std::array<uint64_t, 64>, 2>& passed_pawn_masks() {
    static const std::array<std::array<uint64_t, 64>, 2> masks = [] {
        std::array<std::array<uint64_t, 64>, 2> result{};
        for (int square = 0; square < 64; ++square) {
            const int file = square & 7;
            const int rank = square >> 3;
            for (int r = rank + 1; r < 8; ++r) {
                for (int f = std::max(0, file - 1); f <= std::min(7, file + 1); ++f) {
                    result[0][square] |= 1ULL << (r * 8 + f);
                }
            }
            for (int r = rank - 1; r >= 0; --r) {
                for (int f = std::max(0, file - 1); f <= std::min(7, file + 1); ++f) {
                    result[1][square] |= 1ULL << (r * 8 + f);
                }
            }
        }
        return result;
    }();
    return masks;
}

struct TaperedScore {
    int middlegame = 0;
    int endgame = 0;
};

TaperedScore weighted_score(const TaperedScore& score, int weight) {
    return {
        static_cast<int>(static_cast<long long>(score.middlegame) * weight / 100),
        static_cast<int>(static_cast<long long>(score.endgame) * weight / 100)
    };
}

int blend_score(const TaperedScore& score, int phase) {
    return (score.middlegame * phase + score.endgame * (24 - phase)) / 24;
}

uint64_t pawn_attacks(uint64_t pawns, bool is_white) {
    constexpr uint64_t FILE_A = 0x0101010101010101ULL;
    constexpr uint64_t FILE_H = 0x8080808080808080ULL;
    if (is_white) {
        return ((pawns & ~FILE_A) << 7) | ((pawns & ~FILE_H) << 9);
    }
    return ((pawns & ~FILE_A) >> 9) | ((pawns & ~FILE_H) >> 7);
}

bool pawn_protects_square(uint64_t pawns, int square, bool is_white) {
    return (PAWN_ATT[is_white ? 1 : 0][square] & pawns) != 0;
}

TaperedScore pawn_structure_terms() {
    constexpr uint64_t FILE_A = 0x0101010101010101ULL;
    const uint64_t pawns[2] = {Board.bitboard[WP], Board.bitboard[BP]};
    struct PawnEntry { uint64_t key = 0; int mg = 0; int eg = 0; bool used = false; };
    static thread_local PawnEntry pawn_cache[65536];
    const uint64_t key = pawns[0] ^ (pawns[1] * 0x9E3779B97F4A7C15ULL);
    PawnEntry& entry = pawn_cache[key & 65535];
    if (entry.used && entry.key == key) return {entry.mg, entry.eg};
    const auto& passed_masks = passed_pawn_masks();
    TaperedScore score;

    for (int file = 0; file < 8; ++file) {
        const uint64_t file_mask = FILE_A << file;
        const int white_count = __builtin_popcountll(pawns[0] & file_mask);
        const int black_count = __builtin_popcountll(pawns[1] & file_mask);
        score.middlegame -= 12 * std::max(0, white_count - 1);
        score.middlegame += 12 * std::max(0, black_count - 1);
        score.endgame -= 16 * std::max(0, white_count - 1);
        score.endgame += 16 * std::max(0, black_count - 1);
    }

    for (int color = 0; color < 2; ++color) {
        const bool is_white = color == 0;
        const int sign = is_white ? 1 : -1;
        const uint64_t friendly = pawns[color];
        const uint64_t enemy = pawns[1 - color];
        const uint64_t enemy_pawn_attacks = pawn_attacks(enemy, !is_white);
        uint64_t remaining = friendly;
        while (remaining) {
            const int square = __builtin_ctzll(remaining);
            remaining &= remaining - 1;
            const int file = square & 7;
            const int rank = square >> 3;
            const uint64_t adjacent_files =
                (file > 0 ? FILE_A << (file - 1) : 0) |
                (file < 7 ? FILE_A << (file + 1) : 0);
            const bool isolated = (friendly & adjacent_files) == 0;
            const bool passed = (enemy & passed_masks[color][square]) == 0;
            const bool chained = pawn_protects_square(friendly, square, is_white);

            if (isolated) {
                score.middlegame -= sign * 11;
                score.endgame -= sign * 15;
            }
            if (chained) {
                score.middlegame += sign * 7;
                score.endgame += sign * 9;
            }

            const int forward = square + (is_white ? 8 : -8);
            if (!passed && forward >= 0 && forward < 64 &&
                (enemy_pawn_attacks & (1ULL << forward)) && !chained) {
                score.middlegame -= sign * 9;
                score.endgame -= sign * 12;
            }

            if (passed) {
                const int relative_rank = is_white ? rank : 7 - rank;
                static constexpr int PASSER_MG[8] = {0, 3, 7, 13, 22, 38, 65, 0};
                static constexpr int PASSER_EG[8] = {0, 5, 12, 22, 40, 70, 120, 0};
                score.middlegame += sign * PASSER_MG[relative_rank];
                score.endgame += sign * PASSER_EG[relative_rank];
            }
        }
    }
    entry.key = key;
    entry.mg = score.middlegame;
    entry.eg = score.endgame;
    entry.used = true;
    return score;
}

TaperedScore bishop_quality_terms() {
    TaperedScore score;
    const int white_bishops = __builtin_popcountll(Board.bitboard[WB]);
    const int black_bishops = __builtin_popcountll(Board.bitboard[BB]);
    if (white_bishops >= 2) {
        score.middlegame += 35;
        score.endgame += 45;
    }
    if (black_bishops >= 2) {
        score.middlegame -= 35;
        score.endgame -= 45;
    }

    for (int color = 0; color < 2; ++color) {
        const int sign = color == 0 ? 1 : -1;
        const uint64_t bishops = Board.bitboard[WB + (color == 0 ? 0 : 6)];
        const uint64_t own_pawns = Board.bitboard[WP + (color == 0 ? 0 : 6)];
        uint64_t remaining = bishops;
        while (remaining) {
            const int square = __builtin_ctzll(remaining);
            remaining &= remaining - 1;
            const bool dark_square = ((square & 7) + (square >> 3)) % 2 == 0;
            uint64_t same_color_pawns = own_pawns;
            int blocked_pawns = 0;
            while (same_color_pawns) {
                const int pawn_square = __builtin_ctzll(same_color_pawns);
                same_color_pawns &= same_color_pawns - 1;
                if ((((pawn_square & 7) + (pawn_square >> 3)) % 2 == 0) == dark_square) {
                    ++blocked_pawns;
                }
            }
            const uint64_t mobility = pseudomove_bishop(square, color == 0) &
                ~(color == 0 ? Board.WHITE_OCCUPANCY : Board.BLACK_OCCUPANCY);
            const int mobility_bonus = std::min(8, __builtin_popcountll(mobility));
            score.middlegame -= sign * std::min(12, blocked_pawns * 2);
            score.middlegame += sign * mobility_bonus;
            score.endgame -= sign * std::min(8, blocked_pawns);
            score.endgame += sign * (mobility_bonus / 2);
        }
    }
    return score;
}

TaperedScore activity_terms() {
    TaperedScore score;
    const int mobility_difference =
        count_pseudomove(true) - count_pseudomove(false);
    score.middlegame += mobility_difference * 2;
    score.endgame += mobility_difference;

    for (int color = 0; color < 2; ++color) {
        const bool is_white = color == 0;
        const int sign = is_white ? 1 : -1;
        const uint64_t friendly_pawns = Board.bitboard[WP + (is_white ? 0 : 6)];
        const uint64_t enemy_pawns = Board.bitboard[WP + (is_white ? 6 : 0)];
        const uint64_t enemy_pawn_attacks = pawn_attacks(enemy_pawns, !is_white);
        for (int piece_type = WN; piece_type <= WB; ++piece_type) {
            const uint64_t pieces = Board.bitboard[piece_type + (is_white ? 0 : 6)];
            uint64_t remaining = pieces;
            while (remaining) {
                const int square = __builtin_ctzll(remaining);
                remaining &= remaining - 1;
                const int rank = square >> 3;
                const int file = square & 7;
                const int relative_rank = is_white ? rank : 7 - rank;
                if (relative_rank < 3 || relative_rank > 5 || file < 2 || file > 5) {
                    continue;
                }
                if (pawn_protects_square(friendly_pawns, square, is_white) &&
                    !(enemy_pawn_attacks & (1ULL << square))) {
                    const int bonus = piece_type == WN ? 22 : 13;
                    score.middlegame += sign * bonus;
                    score.endgame += sign * (bonus / 2);
                }
            }
        }
    }
    return score;
}

TaperedScore rook_activity_terms() {
    constexpr uint64_t FILE_A = 0x0101010101010101ULL;
    TaperedScore score;
    const uint64_t pawns[2] = {Board.bitboard[WP], Board.bitboard[BP]};
    for (int color = 0; color < 2; ++color) {
        const int sign = color == 0 ? 1 : -1;
        const uint64_t rooks = Board.bitboard[WR + (color == 0 ? 0 : 6)];
        uint64_t remaining = rooks;
        while (remaining) {
            const int square = __builtin_ctzll(remaining);
            remaining &= remaining - 1;
            const int file = square & 7;
            const int rank = square >> 3;
            const uint64_t file_mask = FILE_A << file;
            const bool own_pawn = (pawns[color] & file_mask) != 0;
            const bool enemy_pawn = (pawns[1 - color] & file_mask) != 0;
            if (!own_pawn) {
                score.middlegame += sign * (enemy_pawn ? 10 : 18);
                score.endgame += sign * (enemy_pawn ? 8 : 14);
            }
            const int relative_rank = color == 0 ? rank : 7 - rank;
            if (relative_rank == 6) {
                score.middlegame += sign * 16;
                score.endgame += sign * 22;
            }
        }
    }
    return score;
}

TaperedScore threats_and_weak_squares_terms(
    uint64_t white_attacks, uint64_t black_attacks) {
    TaperedScore score;
    const uint64_t white_pawn_attacks = pawn_attacks(Board.bitboard[WP], true);
    const uint64_t black_pawn_attacks = pawn_attacks(Board.bitboard[BP], false);

    for (int color = 0; color < 2; ++color) {
        const int sign = color == 0 ? 1 : -1;
        const bool is_white = color == 0;
        const uint64_t own_attacks = is_white ? white_attacks : black_attacks;
        const uint64_t enemy_attacks = is_white ? black_attacks : white_attacks;
        const uint64_t enemy_pawn_attacks =
            is_white ? black_pawn_attacks : white_pawn_attacks;
        const uint64_t enemy_pieces =
            Board.bitboard[WN + (is_white ? 6 : 0)] |
            Board.bitboard[WB + (is_white ? 6 : 0)] |
            Board.bitboard[WR + (is_white ? 6 : 0)] |
            Board.bitboard[WQ + (is_white ? 6 : 0)];
        const int attacked = __builtin_popcountll(own_attacks & enemy_pieces);
        const int undefended = __builtin_popcountll(
            own_attacks & enemy_pieces & ~enemy_attacks);
        score.middlegame += sign * (attacked * 3 + undefended * 9);
        score.endgame += sign * (attacked * 2 + undefended * 6);

        const uint64_t own_half = is_white
            ? 0x00000000FFFFFFFFULL : 0xFFFFFFFF00000000ULL;
        const uint64_t own_pawn_attacks =
            is_white ? white_pawn_attacks : black_pawn_attacks;
        const int holes = std::min(10, __builtin_popcountll(
            enemy_pawn_attacks & own_half & ~own_pawn_attacks));
        score.middlegame -= sign * holes * 2;
        score.endgame -= sign * holes;
    }
    return score;
}

TaperedScore space_terms(uint64_t white_attacks, uint64_t black_attacks) {
    const uint64_t central_space = 0x00003C3C3C3C0000ULL;
    const uint64_t white_zone = central_space & 0x00000000FFFFFFFFULL;
    const uint64_t black_zone = central_space & 0xFFFFFFFF00000000ULL;
    const uint64_t white_control =
        white_attacks & white_zone & ~Board.BLACK_OCCUPANCY;
    const uint64_t black_control =
        black_attacks & black_zone & ~Board.WHITE_OCCUPANCY;
    const int difference = __builtin_popcountll(white_control) -
        __builtin_popcountll(black_control);
    return {difference * 2, difference};
}

TaperedScore king_safety_terms(bool is_white, uint64_t enemy_attacks) {
    TaperedScore score;
    const uint64_t king = Board.bitboard[is_white ? WK : BK];
    if (!king) return score;
    const int king_square = __builtin_ctzll(king);
    const int rank = king_square >> 3;
    const int file = king_square & 7;
    const int direction = is_white ? 1 : -1;
    const uint64_t friendly_pawns = Board.bitboard[WP + (is_white ? 0 : 6)];
    const uint64_t enemy_pawns = Board.bitboard[WP + (is_white ? 6 : 0)];

    for (int distance = 1; distance <= 2; ++distance) {
        const int shelter_rank = rank + direction * distance;
        if (shelter_rank < 0 || shelter_rank > 7) continue;
        for (int df = -1; df <= 1; ++df) {
            const int shelter_file = file + df;
            if (shelter_file < 0 || shelter_file > 7) continue;
            const uint64_t square = 1ULL << (shelter_rank * 8 + shelter_file);
            const int weight = distance == 1 ? 9 : 4;
            if (friendly_pawns & square) {
                score.middlegame += weight;
            } else if (distance == 1) {
                score.middlegame -= 5;
            }
        }
    }

    uint64_t storm = enemy_pawns;
    while (storm) {
        const int pawn_square = __builtin_ctzll(storm);
        storm &= storm - 1;
        const int pawn_rank = pawn_square >> 3;
        const int pawn_file = pawn_square & 7;
        const int file_distance = std::abs(pawn_file - file);
        const int forward_distance = is_white
            ? pawn_rank - rank : rank - pawn_rank;
        if (file_distance <= 2 && forward_distance >= 1 && forward_distance <= 4) {
            score.middlegame -=
                (5 - forward_distance) * (3 - file_distance) * 2;
        }
    }

    for (int dr = -1; dr <= 1; ++dr) {
        for (int df = -1; df <= 1; ++df) {
            const int target_rank = rank + dr;
            const int target_file = file + df;
            if (target_rank < 0 || target_rank > 7 ||
                target_file < 0 || target_file > 7) continue;
            if (enemy_attacks & (1ULL << (target_rank * 8 + target_file))) {
                score.middlegame -= 7;
            }
        }
    }
    return score;
}

TaperedScore all_positional_terms() {
    TaperedScore score;
    const uint64_t white_attacks = attacks(true);
    const uint64_t black_attacks = attacks(false);
    const TaperedScore terms[] = {
        weighted_score(pawn_structure_terms(), EVALUATION_OPTIONS.pawn_weight),
        weighted_score(bishop_quality_terms(), EVALUATION_OPTIONS.bishop_weight),
        weighted_score(activity_terms(), EVALUATION_OPTIONS.activity_weight),
        weighted_score(rook_activity_terms(), EVALUATION_OPTIONS.rook_weight),
        weighted_score(threats_and_weak_squares_terms(white_attacks, black_attacks),
                       EVALUATION_OPTIONS.threats_weight),
        weighted_score(space_terms(white_attacks, black_attacks),
                       EVALUATION_OPTIONS.space_weight)
    };
    for (const TaperedScore& term : terms) {
        score.middlegame += term.middlegame;
        score.endgame += term.endgame;
    }
    const TaperedScore white_king = weighted_score(
        king_safety_terms(true, black_attacks),
        EVALUATION_OPTIONS.king_safety_weight);
    const TaperedScore black_king = weighted_score(
        king_safety_terms(false, white_attacks),
        EVALUATION_OPTIONS.king_safety_weight);
    score.middlegame += white_king.middlegame - black_king.middlegame;
    score.endgame += white_king.endgame - black_king.endgame;
    return score;
}
}

//FUNCTIONS
EvaluationOptions EVALUATION_OPTIONS;

int classic_board_evaluation() {
    int mg_score = 0;
    int eg_score = 0;
    int phase = get_game_phase();
    for (int i = 0; i < 12; ++i) {
        uint64_t board = Board.bitboard[i];
        while (board) {
            int idx;
            std::tie(idx, board) = pop_lsb(board);
            int piece_type;
            int sign;
            if (i < 6) {
                piece_type = i;
                sign = 1;
            } else {
                piece_type = i - 6;
                idx = idx ^ 56;
                sign = -1;
            }
            mg_score += (VALUES[piece_type] + PST_MG[piece_type][idx]) * sign;
            eg_score += (VALUES[piece_type] + PST_EG[piece_type][idx]) * sign;
        }
    }
    
    int score = (mg_score * phase + eg_score * (24 - phase)) / 24;
    score += blend_score(all_positional_terms(), phase);
    if (!Board.WHITES_MOVE) {
        score = -score;
    }
    return score;
}

void adjust_incremental_evaluation(int piece, int square, int direction) {
    const int piece_type = piece % 6;
    const int color_sign = piece < 6 ? 1 : -1;
    const int idx = piece < 6 ? square : square ^ 56;
    const int value_sign = direction * color_sign;
    Board.eval_mg += value_sign * (VALUES[piece_type] + PST_MG[piece_type][idx]);
    Board.eval_eg += value_sign * (VALUES[piece_type] + PST_EG[piece_type][idx]);

    static constexpr int PHASE_VALUES[6] = {0, 1, 1, 2, 4, 0};
    Board.eval_phase += direction * PHASE_VALUES[piece_type];
}

void init_incr_evaluation() {
    Board.eval_mg = 0;
    Board.eval_eg = 0;
    Board.eval_phase = 0;
    Board.eval_initialized = false;
    for (int piece = 0; piece < 12; ++piece) {
        uint64_t pieces = Board.bitboard[piece];
        while (pieces) {
            const int square = __builtin_ctzll(pieces);
            pieces &= pieces - 1;
            adjust_incremental_evaluation(piece, square, 1);
        }
    }
    Board.eval_initialized = true;
}

void ensure_incremental_evaluation() {
    if (!Board.eval_initialized) {
        init_incr_evaluation();
    }
}

int fast_board_evaluation(int alpha, int beta) {
    if (NNUE_USE && nnue_ready()) {
        return nnue_evaluate();
    }
    ensure_incremental_evaluation();
    const int phase = std::min(Board.eval_phase, 24);
    int score = (Board.eval_mg * phase + Board.eval_eg * (24 - phase)) / 24;
    int side_score = Board.WHITES_MOVE ? score : -score;
    if (side_score > beta + 350 || side_score < alpha - 350) {
        return side_score;
    }
    score += blend_score(all_positional_terms(), phase);
    if (!Board.WHITES_MOVE) score = -score;
    return score;
}

int get_game_phase() {
    int phase = 0;
    int PHASE_VALUES[6] = {0, 1, 1, 2, 4, 0};
    for (int i = 0; i < 12; ++i) {
        int piece_type = (i < 6) ? i : i - 6;
        phase += PHASE_VALUES[piece_type] * __builtin_popcountll(Board.bitboard[i]);
    }
    return std::min(phase, 24);
}

int evaluate_bishop_pair(){
    return blend_score(bishop_quality_terms(), get_game_phase());
}

int pawn_structure(){
    return blend_score(pawn_structure_terms(), get_game_phase());
}

int mobility_gain(){
    return blend_score(activity_terms(), get_game_phase());
}

int king_safety(bool is_white){
    return blend_score(
        king_safety_terms(is_white, attacks(!is_white)), get_game_phase());
}

int king_score(){
    const uint64_t white_attacks = attacks(true);
    const uint64_t black_attacks = attacks(false);
    TaperedScore score = king_safety_terms(true, black_attacks);
    const TaperedScore black = king_safety_terms(false, white_attacks);
    score.middlegame -= black.middlegame;
    score.endgame -= black.endgame;
    return blend_score(score, get_game_phase());
}