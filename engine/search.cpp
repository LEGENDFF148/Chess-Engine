// IMPORTS
#include "search.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <chrono>
#include <atomic>

thread_local int node = 0;
thread_local bool SEARCH_HELPER = false;
int LMR_TABLE[65][257];
SearchOptions SEARCH_OPTIONS;
std::atomic<bool> STOP_SEARCH{false};
std::atomic<long long> SEARCH_HELPER_NODE_COUNT{0};
void request_stop_search() { STOP_SEARCH.store(true); }
void reset_stop_search() { STOP_SEARCH.store(false); }

namespace {
constexpr int MAX_HISTORY_SCORE = 8192;
thread_local int history_scores[2][64][64]{};
thread_local Move pv_table[MAX_PLY][MAX_PLY];
thread_local int pv_length[MAX_PLY + 1];

// Root-only state shared between the iterative-deepening driver and negamax.
thread_local Move root_best_move(-1, -1, -1);   // best move found by the current root search
thread_local Move root_hint(-1, -1, -1);        // previous iteration's best move (ordered first)

struct OrderedMove {
    Move move;
    int score;
    int see;
    bool capture;
};

thread_local bool timed_search = false;
thread_local bool search_stopped = false;
thread_local std::chrono::steady_clock::time_point search_deadline;
thread_local Move excluded_move[MAX_PLY]{};
thread_local int double_extension_count[MAX_PLY]{};

bool time_expired(bool force_check = false) {
    if (!force_check && (node & 1023) != 0) return false;
    if (STOP_SEARCH.load()) {
        search_stopped = true;
        return true;
    }
    if (!timed_search) return false;
    if (std::chrono::steady_clock::now() < search_deadline) return false;
    search_stopped = true;
    return true;
}

bool is_capture_move(const Move& move) {
    const int to = move.to_idx();
    if (get_piece_at_square(to) != -1) return true;
    const int piece = get_piece_at_square(move.from_idx());
    return (piece == WP || piece == BP) && Board.EN_PASANT == to;
}

// Does a quiet (non-capture) move give check? Futility and late-move pruning
// may only skip quiet moves, so a checking quiet must never be pruned.
bool move_gives_check(int from, int to, bool is_white) {
    uint64_t king_bb = is_white ? Board.bitboard[BK] : Board.bitboard[WK];
    if (!king_bb) return false;
    const int ksq = static_cast<int>(__builtin_ctzll(king_bb));
    const int piece = get_piece_at_square(from);
    if (piece == -1) return false;
    // Occupancy after the quiet move: origin cleared, destination occupied.
    const uint64_t occ = (Board.TOTAL_OCCUPANCY & ~(1ULL << from)) | (1ULL << to);
    const int pt = piece % 6;
    if (pt == WP) return (PAWN_ATT[0][to] & (1ULL << ksq)) != 0;
    if (pt == BP) return (PAWN_ATT[1][to] & (1ULL << ksq)) != 0;
    if (pt == WN || pt == BN) return (KNIGHT_ATT[to] & (1ULL << ksq)) != 0;
    if (pt == WK || pt == BK) return (KING_ATT[to] & (1ULL << ksq)) != 0;
    if ((pt == WB || pt == BB || pt == WQ || pt == BQ) &&
        (bishop_att(to, occ) & (1ULL << ksq))) return true;
    if ((pt == WR || pt == WQ || pt == BR || pt == BQ) &&
        (rook_att(to, occ) & (1ULL << ksq))) return true;
    return false;
}

bool is_repetition(int ply) {
    if (ply <= 0) return false;
    const int history_size = static_cast<int>(Board.POSITION_HISTORY.size());
    const int earliest = std::max(0, history_size - 1 - Board.HALF_MOVECOUNTER);
    for (int i = history_size - 2; i >= earliest; i -= 2) {
        if (i >= 0 && Board.POSITION_HISTORY[i] == Board.position_hash) {
            return true;
        }
    }
    return false;
}

int history_score(bool white, const Move& move) {
    return history_scores[white ? 0 : 1][move.from_idx()][move.to_idx()];
}

int score_move(const Move& move, int ply, const Move& tt_move,
               bool capture, int see) {
    if (move == tt_move && tt_move.is_valid()) return 1000000;

    int score = 0;
    if (capture) {
        if (see >= 0) {
            score = 100000 + see;               // good captures
        } else {
            score = see - 100000;               // losing captures: ordered after all quiets
        }
    } else {
        score = history_score(Board.WHITES_MOVE, move);
        if (ply < MAX_PLY) {
            for (int k = 0; k < 2; ++k) {
                const auto& killer = KILLER_MOVES[ply][k];
                if (move.from_idx() == killer.first && move.to_idx() == killer.second) {
                    score += 10000 - k * 1000;
                }
            }
        }
    }

    if (move.promotion() != -1) {
        score += 50000 + RAW_VALUES[move.promotion() % 6] - RAW_VALUES[WP];
    }
    return score;
}

void order_moves(const MoveList& moves,
                 std::array<OrderedMove, MoveList::CAPACITY>& ordered,
                 int ply, const Move& tt_move) {
    for (size_t i = 0; i < moves.size(); ++i) {
        const Move move = moves[i];
        const bool capture = is_capture_move(move);
        const int see = capture ? static_exchange_evaluation(move) : 0;
        ordered[i] = {move, score_move(move, ply, tt_move, capture, see),
                      capture ? see : -INF_SCORE, capture};
    }
}

void pick_next(std::array<OrderedMove, MoveList::CAPACITY>& moves,
               size_t count, size_t idx) {
    size_t best_idx = idx;
    for (size_t i = idx + 1; i < count; ++i) {
        if (moves[i].score > moves[best_idx].score) best_idx = i;
    }
    std::swap(moves[idx], moves[best_idx]);
}

void update_history(bool white, const Move& move, int bonus) {
    int& score = history_scores[white ? 0 : 1][move.from_idx()][move.to_idx()];
    score += bonus - score * std::abs(bonus) / MAX_HISTORY_SCORE;
    score = std::max(-MAX_HISTORY_SCORE, std::min(MAX_HISTORY_SCORE, score));
}
}

// FUNCTIONS
int move_ordering(const Move &move) {
    const bool capture = is_capture_move(move);
    const int see = capture ? static_exchange_evaluation(move) : 0;
    return score_move(move, 0, Move(), capture, see);
}

void clear_search_heuristics() {
    for (int color = 0; color < 2; ++color) {
        for (int from = 0; from < 64; ++from) {
            std::fill(history_scores[color][from],
                      history_scores[color][from] + 64, 0);
        }
    }
    for (int ply = 0; ply < MAX_PLY; ++ply) {
        KILLER_MOVES[ply][0] = {-1, -1};
        KILLER_MOVES[ply][1] = {-1, -1};
    }
}

void initialize_LMR(){
    for(int i=0;i<65;i++){
        for(int j=0;j<257;j++){
            if(i<2||j<3){
                LMR_TABLE[i][j]=0;
            }else{
                LMR_TABLE[i][j]=static_cast<int>(
                    1.0 + std::log(i) * std::log(j) *
                    SEARCH_OPTIONS.lmr_scale_percent / 200.0);
            }
        }
    }
}

int quiscene(int alpha, int beta, int ply)
{
    node++;
    if (ply >= MAX_PLY) return fast_board_evaluation(alpha, beta);
    if (time_expired()) return fast_board_evaluation(alpha, beta);
    uint64_t qkey = get_key();
    TTEntry qentry;
    if (probe(qkey, qentry) && qentry.depth == 0) {
        int qs = score_from_tt(qentry.score, ply);
        if (qentry.flag() == TT_EXACT) return qs;
        if (qentry.flag() == TT_LOWER && qs >= beta) return qs;
        if (qentry.flag() == TT_UPPER && qs <= alpha) return qs;
    }
    bool in_check = is_in_check(Board.WHITES_MOVE);
    int eval = in_check ? -INF_SCORE : fast_board_evaluation(alpha, beta);
    const int original_alpha = alpha;
    if (!in_check)
    {
        if (eval >= beta)
        {
            store(qkey, 0, score_to_tt(eval, ply), TT_LOWER, Move());
            return eval;
        }
        alpha = std::max(alpha, eval);
        // Delta pruning: even winning a queen cannot reach alpha.
        // Not stored in the TT: eval is not a valid upper bound here.
        if (eval + SEARCH_OPTIONS.delta_base_margin +
                SEARCH_OPTIONS.delta_piece_margin < alpha) {
            return eval;
        }
    }
    MoveList moves;
    if (in_check)
        moves = genrate_all_legal_list(Board.WHITES_MOVE);
    else
        moves = genrate_all_captures_list(Board.WHITES_MOVE);
    if (moves.empty())
    {
        if (in_check)
            return -MATE_SCORE + ply;
        store(qkey, 0, score_to_tt(alpha, ply),
              alpha > original_alpha ? TT_EXACT : TT_UPPER, Move());
        return alpha;
    }
    std::array<OrderedMove, MoveList::CAPACITY> ordered_moves;
    order_moves(moves, ordered_moves, ply, Move());
    for (size_t move_idx = 0; move_idx < moves.size(); ++move_idx)
    {
        pick_next(ordered_moves, moves.size(), move_idx);
        const OrderedMove ordered = ordered_moves[move_idx];
        const Move m = ordered.move;
        if (!in_check && m.promotion() == -1 && ordered.capture &&
            static_exchange_evaluation(m) < 0) {
            continue;
        }
        make_move(m.from_idx(), m.to_idx(), Board.WHITES_MOVE, m.promotion(), false);
        if (!in_check && ordered.see != -INF_SCORE && m.promotion() == -1 &&
            ordered.see < -100 && !is_in_check(Board.WHITES_MOVE)) {
            undo_move();
            continue;
        }
        int score = -quiscene(-beta, -alpha, ply + 1);
        undo_move();
        if (search_stopped) return alpha;
        if (score >= beta) {
            store(qkey, 0, score_to_tt(score, ply), TT_LOWER, m);
            return score;
        }
        alpha = std::max(alpha, score);
    }
    return alpha;
}

// Single search function used for both the root (ply == 0) and interior nodes.
// At the root: no TT cutoffs, no repetition/50-move/mate-distance shortcuts,
// no null move, no futility/late-move pruning. Everything else (move ordering,
// check extension, PVS, history/killers, TT store, PV tracking) is shared.
int negamax(int depth, int alpha, int beta, int ply, bool allow_null, int extensions)
{
    const bool root = (ply == 0);
    const bool excluded_node = excluded_move[ply].is_valid();
    if (!excluded_node) {
        pv_length[ply] = ply;   // reset first so parents never copy a stale PV
    }

    node += 1;
    if (ply >= MAX_PLY) return fast_board_evaluation(alpha, beta);
    if (time_expired()) return fast_board_evaluation();

    if (!root && !excluded_node) {
        alpha = std::max(alpha, -MATE_SCORE + ply);
        beta = std::min(beta, MATE_SCORE - ply - 1);
        if (alpha >= beta) return alpha;
        if (is_repetition(ply)) return 0;
        if (Board.HALF_MOVECOUNTER >= 100 && !is_in_check(Board.WHITES_MOVE)) return 0;
    }
    if (depth <= 0)
    {
        return quiscene(alpha, beta, ply);
    }
    const int or_alpha = alpha;
    const int or_beta = beta;
    Move best_move(-1, -1, -1);
    uint64_t key = get_key();
    TTEntry tt_entry;
    Move tt_best_move(-1, -1, -1);
    bool has_tt = probe(key, tt_entry);
    if (has_tt && !excluded_node)
    {
        tt_best_move = tt_entry.best_move();
        if (!root && !excluded_node) {
            int tt_depth = tt_entry.depth;
            int tt_score = score_from_tt(tt_entry.score, ply);
            int tt_flag = tt_entry.flag();
            if (tt_depth >= depth)
            {
                if (tt_flag == TT_EXACT) return tt_score;
                if (tt_flag == TT_LOWER && tt_score >= beta) return tt_score;
                if (tt_flag == TT_UPPER && tt_score <= alpha) return tt_score;
            }
        }
    }
    // At the root the previous iteration's best move is the ordering hint.
    if (root && root_hint.is_valid()) tt_best_move = root_hint;

    MoveList moves = genrate_all_legal_list(Board.WHITES_MOVE);
    const bool in_check = is_in_check(Board.WHITES_MOVE);
    if (moves.empty())
    {
        if (excluded_node) return alpha;
        return in_check ? -MATE_SCORE + ply : 0;
    }
    if (excluded_node) {
        bool only_excluded = moves.size() == 1 &&
            moves[0] == excluded_move[ply];
        if (only_excluded) return alpha;
    }

    const bool pv_node = (beta - alpha != 1);
    const bool futility_node = !root && !excluded_node &&
        SEARCH_OPTIONS.use_futility_pruning &&
        !in_check && !pv_node && depth <= 3 &&
        beta < MATE_SCORE - 1000;   // never reverse-futility in mate range
    const bool need_eval = futility_node ||
        (!root && !excluded_node && SEARCH_OPTIONS.use_null_move && depth >= 3);
    const int static_eval = need_eval ? fast_board_evaluation() : 0;

    // Reverse futility pruning (single, option-gated copy).
    if (futility_node &&
        static_eval - SEARCH_OPTIONS.futility_margin * depth >= beta) {
        return static_eval;
    }

    // Null move pruning.
    if (!root && !excluded_node && SEARCH_OPTIONS.use_null_move && depth >= 3 && !in_check &&
        allow_null && !pv_node && beta < MATE_SCORE - 1000 &&
        static_eval >= beta && has_non_pawn_material()) {
        NullMoveState state;
        int R = 2 + depth / 3 +
                (SEARCH_OPTIONS.null_move_reduction - 1);
        if (static_eval - beta > SEARCH_OPTIONS.null_move_margin) ++R;
        const int null_depth = std::max(0, depth - 1 - R);   // clamped
        make_null_move(state);
        int null_score = -negamax(null_depth, -beta, -beta + 1, ply + 1, false, extensions);
        undo_null_move(state);
        if (search_stopped) return 0;
        if (null_score >= beta) {
            // Never trust unproven mate scores coming out of a null search.
            return (null_score >= MATE_SCORE - 1000) ? beta : null_score;
        }
    }

    std::array<OrderedMove, MoveList::CAPACITY> ordered_moves;
    order_moves(moves, ordered_moves, ply, tt_best_move);
    int best_score = -INF_SCORE;
    bool first_search = true;
    int move_number = 0;
    std::array<Move, MoveList::CAPACITY> searched_quiets{};
    size_t searched_quiet_count = 0;
    const bool moving_side = Board.WHITES_MOVE;
    const int history_bonus = std::min(2048, depth * depth * 16);
    for (size_t move_idx = 0; move_idx < moves.size(); ++move_idx)
    {
        pick_next(ordered_moves, moves.size(), move_idx);
        const OrderedMove ordered = ordered_moves[move_idx];
        const Move m = ordered.move;
        if (excluded_node && m == excluded_move[ply]) continue;
        ++move_number;
        const bool quiet = !ordered.capture && m.promotion() == -1;
        bool killer_move = false;
        if (ply < MAX_PLY) {
            for (int k = 0; k < 2; ++k) {
                const auto& killer = KILLER_MOVES[ply][k];
                killer_move = killer_move ||
                    (m.from_idx() == killer.first && m.to_idx() == killer.second);
            }
        }
        const bool is_tt_move = m == tt_best_move && tt_best_move.is_valid();
        if (!root && !excluded_node) {
            if (futility_node && quiet && move_number > 1 &&
                static_eval + SEARCH_OPTIONS.late_move_futility_margin * depth <= alpha &&
                !is_tt_move && !killer_move &&
                !move_gives_check(m.from_idx(), m.to_idx(), Board.WHITES_MOVE)) {
                continue;
            }
            if (SEARCH_OPTIONS.use_late_move_pruning &&
                !in_check && !pv_node && depth <= 3 && quiet &&
                !is_tt_move && !killer_move &&
                !move_gives_check(m.from_idx(), m.to_idx(), Board.WHITES_MOVE) &&
                move_number > (depth == 1 ? 6 : (depth == 2 ? 10 : 14))) {
                continue;
            }
        }
        int singular_extension = 0;
        if (!root && !excluded_node &&
            SEARCH_OPTIONS.use_singular_extensions &&
            depth >= SEARCH_OPTIONS.se_min_depth &&
            has_tt && is_tt_move &&
            tt_entry.depth >= depth - 3 &&
            (tt_entry.flag() == TT_LOWER || tt_entry.flag() == TT_EXACT)) {
            const int tt_score = score_from_tt(tt_entry.score, ply);
            if (std::abs(tt_score) < MATE_SCORE - 1000) {
                const int singular_beta =
                    tt_score - SEARCH_OPTIONS.se_beta_margin * depth;
                const int singular_depth = (depth - 1) / 2;
                const Move previous_excluded = excluded_move[ply];
                excluded_move[ply] = tt_best_move;
                const int singular_score = negamax(
                    singular_depth, singular_beta - 1, singular_beta,
                    ply, false, extensions);
                excluded_move[ply] = previous_excluded;

                if (singular_score < singular_beta) {
                    ++singular_extension;
                    if (singular_score <
                            singular_beta - SEARCH_OPTIONS.se_double_margin &&
                        double_extension_count[ply] <
                            SEARCH_OPTIONS.se_double_limit) {
                        ++singular_extension;
                    }
                } else if (singular_beta >= beta) {
                    return singular_beta;
                } else if (tt_score >= beta) {
                    singular_extension = -1;
                }
            }
        }
        make_move(m.from_idx(), m.to_idx(), Board.WHITES_MOVE, m.promotion(), false);
        int score;
        int child_depth = depth - 1;
        int child_extensions = extensions;
        if (in_check && depth > 1 && extensions < 2) {
            child_depth = depth;
            child_extensions++;
        }
        if (singular_extension > 0) {
            child_depth += singular_extension;
        } else if (singular_extension < 0) {
            child_depth = std::max(1, child_depth - 1);
        }
        const int previous_double_count =
            double_extension_count[ply + 1];
        double_extension_count[ply + 1] =
            double_extension_count[ply] +
            (singular_extension >= 2 ? 1 : 0);
        if (first_search) {
            score = -negamax(child_depth, -beta, -alpha, ply + 1, true, child_extensions);
            first_search = false;
        } else {
            int reduction = 0;
            if (SEARCH_OPTIONS.use_lmr && quiet &&
                !is_in_check(Board.WHITES_MOVE) && !in_check &&
                !pv_node && depth >= 3 && move_number >= 3) {
                reduction = LMR_TABLE[std::min(depth, 64)][std::min(move_number, 256)];
                if (depth >= 5 && move_number >= 6) ++reduction;
                reduction = std::min(reduction, depth - 2);
            }
            score = -negamax(depth - 1 - reduction, -alpha - 1, -alpha, ply + 1,
                             true, child_extensions);
            if (reduction > 0 && score > alpha) {
                score = -negamax(child_depth, -alpha - 1, -alpha, ply + 1,
                                 true, child_extensions);
            }
            if (score > alpha && score < beta) {
                score = -negamax(child_depth, -beta, -alpha, ply + 1,
                                 true, child_extensions);
            }
        }
        undo_move();
        double_extension_count[ply + 1] = previous_double_count;
        if (search_stopped) return best_score;
        if (excluded_node) {
            if (score > alpha) alpha = score;
            if (alpha >= beta) return alpha;
            continue;
        }
        if (score > best_score)
        {
            best_score = score;
            best_move = m;
            if (root) root_best_move = m;
            // Copy only the child's actual PV, not the whole row.
            pv_table[ply][ply] = m;
            const int child_len = pv_length[ply + 1];
            for (int next = ply + 1; next < child_len; ++next) {
                pv_table[ply][next] = pv_table[ply + 1][next];
            }
            pv_length[ply] = std::max(ply + 1, child_len);
        }
        alpha = std::max(alpha, score);
        if (alpha >= beta)
        {
            if (quiet) {
                update_history(moving_side, m, history_bonus);
                for (size_t i = 0; i < searched_quiet_count; ++i) {
                    update_history(moving_side, searched_quiets[i], -history_bonus / 2);
                }
            }
            if (quiet && ply < MAX_PLY)
            {
                KILLER_MOVES[ply][1] = KILLER_MOVES[ply][0];
                KILLER_MOVES[ply][0] = {m.from_idx(), m.to_idx()};
            }
            break;
        }
        if (quiet) searched_quiets[searched_quiet_count++] = m;
    }
    if (excluded_node) return alpha;
    int flag;
    if (!excluded_node) {
        if (best_score <= or_alpha)
            flag = TT_UPPER;
        else if (best_score >= or_beta)
            flag = TT_LOWER;
        else
            flag = TT_EXACT;
        store(key, depth, score_to_tt(best_score, ply), flag, best_move);
    }
    return best_score;
}

// Iterative-deepening driver with aspiration windows. All the actual searching
// (including the root move loop) happens in negamax().
std::pair<Move, int> find_best_move(int depth, int time_limit_ms,
                                   bool advance_tt_generation)
{
    for (int ply = 0; ply < MAX_PLY; ++ply) {
        excluded_move[ply] = Move(-1, -1, -1);
        double_extension_count[ply] = 0;
    }
    if (advance_tt_generation) new_tt_generation();
    node = 0;
    search_stopped = false;
    const bool timed = time_limit_ms > 0;
    timed_search = false;
    if (timed) {
        search_deadline = std::chrono::steady_clock::now() +
            std::chrono::milliseconds(time_limit_ms);
    }

    MoveList root_moves = genrate_all_legal_list(Board.WHITES_MOVE);
    if (root_moves.empty()) {
        return {Move(-1, -1, -1), 0};
    }

    // Fallback so we always return a legal move, even if stopped very early.
    Move best_move = root_moves[0];
    int best_score = fast_board_evaluation();
    root_hint = Move(-1, -1, -1);
    root_best_move = Move(-1, -1, -1);

    for (int i = 1; i <= depth; ++i)
    {
        // Depth 1 is never time-limited so we always finish at least one iteration.
        timed_search = timed && i > 1;
        if (i > 1 && time_expired(true)) break;

        int asp_win = SEARCH_OPTIONS.aspiration_window;
        const bool aspiration = SEARCH_OPTIONS.use_aspiration &&
            i >= SEARCH_OPTIONS.aspiration_depth;
        int alpha = aspiration ? best_score - asp_win : -INF_SCORE;
        int beta = aspiration ? best_score + asp_win : INF_SCORE;

        while (true)
        {
            root_best_move = Move(-1, -1, -1);
            const int score = negamax(i, alpha, beta, 0, false, 0);
            if (search_stopped) break;

            if (score <= alpha && alpha > -INF_SCORE) {          // fail low
                asp_win *= 2;
                alpha = (asp_win > 1000) ? -INF_SCORE
                                         : std::max(-INF_SCORE, alpha - asp_win);
                continue;
            }
            if (score >= beta && beta < INF_SCORE) {             // fail high
                // The move that failed high is at least good: keep it as provisional best.
                if (root_best_move.is_valid()) {
                    best_move = root_best_move;
                    root_hint = root_best_move;
                }
                asp_win *= 2;
                beta = (asp_win > 1000) ? INF_SCORE
                                        : std::min(INF_SCORE, beta + asp_win);
                continue;
            }

            best_score = score;
            if (root_best_move.is_valid()) {
                best_move = root_best_move;
                root_hint = best_move;
            }

            std::string score_text;
            if (std::abs(best_score) > MATE_SCORE - 1000) {
                const int mate_moves = (MATE_SCORE - std::abs(best_score) + 1) / 2;
                score_text = "score mate " +
                    std::to_string(best_score > 0 ? mate_moves : -mate_moves);
            } else {
                score_text = "score cp " + std::to_string(best_score);
            }
            if (!SEARCH_HELPER) std::cout << "info depth " << i
                      << " " << score_text
                      << " nodes " << (node + static_cast<int>(
                            SEARCH_HELPER_NODE_COUNT.load()))
                      << " pv ";
            if (!SEARCH_HELPER) {
                for (int pv = 0; pv < pv_length[0]; ++pv) {
                    if (pv > 0) std::cout << " ";
                    std::cout << idx_to_sq(pv_table[0][pv].from_idx())
                              << idx_to_sq(pv_table[0][pv].to_idx());
                    const int promotion = pv_table[0][pv].promotion();
                    if (promotion >= 0) {
                        const int piece = promotion % 6;
                        if (piece == WQ) std::cout << 'q';
                        else if (piece == WR) std::cout << 'r';
                        else if (piece == WB) std::cout << 'b';
                        else if (piece == WN) std::cout << 'n';
                    }
                }
                std::cout << std::endl;
            }
            break;
        }
        if (search_stopped) break;
    }
    timed_search = false;
    return {best_move, best_score};
}

int get_search_node_count() {
    return node;
}