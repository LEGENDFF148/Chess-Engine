// IMPORTS
#include "search.h"
#include <cmath>
#include <algorithm>

int node = 0;
int LMR_TABLE[65][257];

// FUNCTIONS
int move_ordering(const Move &move)
{
    int from_piece = get_piece_at_square(move.from);
    int captured_piece = get_piece_at_square(move.to);
    int promotion = move.promotion;
    int score = 0;
    if (captured_piece != -1)
    {
        score += 10 * VALUES[captured_piece % 6] - VALUES[from_piece % 6];
    }
    if (promotion != -1)
    {
        score += 800;
    }
    return score;
}

void initialize_LMR(){
    for(int i=0;i<65;i++){
        for(int j=0;j<257;j++){
            if(i<3||j<2){
                LMR_TABLE[i][j]=0;
            }else{
                LMR_TABLE[i][j]=static_cast<int>(std::log(i)*std::log(j)/2.00);
            }
        }
    }
}

void pick_next(std::vector<Move>& moves, std::vector<int> &scores, int index){
    int best_index=index;
    int best_score=scores[index];
    for(int i=index+1;i<moves.size();i++){
        if(scores[i]>best_score){
            best_score= scores[i];
            best_index=i;
        }
    }
    std::swap(moves[index],moves[best_index]);
    std::swap(scores[index],scores[best_index]);
}

int quiscene(int alpha, int beta, int ply)
{
    node++;
    int eval = classic_board_evaluation();
    // Safety limit against excessively deep tactical sequences
    if (ply >= 64)
        return eval;
    bool in_check = is_in_check(Board.WHITES_MOVE);
    // Stand-pat is not allowed when in check
    if (!in_check)
    {
        if (eval >= beta)
            return beta;
        alpha = std::max(alpha, eval);
    }
    std::vector<Move> moves;
    if (in_check)
        moves = genrate_all_legal(Board.WHITES_MOVE);
    else
        moves = genrate_all_captures(Board.WHITES_MOVE);
    if (moves.empty())
    {
        if (in_check)
            return -100000 + ply;
        return alpha;
    }

    for (const auto& m : moves)
    {
        make_move(m.from, m.to, Board.WHITES_MOVE, m.promotion, false);

        int score = -quiscene(-beta, -alpha, ply + 1);

        undo_move();

        if (score >= beta)
            return beta;

        alpha = std::max(alpha, score);
    }

    return alpha;
}

int negamax(int depth, int alpha, int beta, int ply,bool allow_null)
{
    node += 1;
    if (depth == 0)
    {
        return classic_board_evaluation();
    }
    int or_alpha = alpha;
    int or_beta = beta;
    Move best_move("", "", -1);
    PositionKey key = get_key();
    TTEntry tt_entry;
    Move tt_best_move("","",-1);
    bool has_tt = probe(key, tt_entry);
    if (has_tt)
    {
        tt_best_move = tt_entry.best_move;
        int tt_depth = tt_entry.depth;
        int tt_score = tt_entry.score;
        int tt_flag = tt_entry.flag;
        if (tt_depth >= depth)
        {
            if (tt_flag == 0)
            {
                return tt_score;
            }
            if (tt_flag == 1 && tt_score >= beta)
            {
                return tt_score;
            }
            if (tt_flag == 2 && tt_score <= alpha)
            {
                return tt_score;
            }
        }
    }

    std::vector<Move> moves = genrate_all_legal(Board.WHITES_MOVE);
    bool in_check=is_in_check(Board.WHITES_MOVE);
    if (moves.empty())
    {
        if (in_check)
        {
            return -100000 + ply;
        }
        else
        {
            return 0;
        }
    }
    // std::stable_sort(moves.begin(), moves.end(), [](const Move &a, const Move &b)
    //                 { return move_ordering(a) > move_ordering(b); });
    std::vector<int> scores;
    scores.reserve(moves.size());
    int score_idx=0;
    for(const auto& m : moves){
        scores[score_idx++]=move_ordering(m);
    }
    for(int i=0;i<moves.size();i++){
        pick_next(moves,scores,i);
    }
    auto it_tt = std::find(moves.begin(), moves.end(), tt_best_move);
        if (it_tt != moves.end() && !tt_best_move.from.empty())
        {
            Move m = *it_tt;
            moves.erase(it_tt);
            moves.insert(moves.begin(), m);
        }

    // std::sort(moves.begin()+1, moves.end(),
    // [](const Move& a, const Move& b) {
    //     return move_ordering(a) > move_ordering(b);
    // });

    if (ply < 64 && moves.size()>1)
    {
        for (int k = 1; k >= 0; --k)
        {
            auto killer = KILLER_MOVES[ply][k];
            if (!killer.first.empty())
            {
                for (auto it = moves.begin()+1; it != moves.end(); ++it)
                {
                    if (it->from == killer.first && it->to == killer.second)
                    {
                        Move km = *it;
                        moves.erase(it);
                        moves.insert(moves.begin()+1, km);
                        break;
                    }
                }
            }
        }
    }

    if(depth>=3 && !in_check && allow_null && beta - alpha ==1 && has_non_pawn_material()){
            NullMoveState state;
            int reduced_depth=2+depth/4;
            int null_depth=depth-1-reduced_depth;
            make_null_move(state);
            int null_score = -negamax(null_depth,-beta,-beta+1,ply+1,false);
            undo_null_move(state);
            if(null_score>=beta){
                return beta;
            }
        }

    int best_score = -INF_SCORE;
    bool first_search=true;
    int move_number=0;
    for (const auto& m : moves)
    {
        ++move_number;
        int captured_piece = get_piece_at_square(m.to);
        make_move(m.from, m.to, Board.WHITES_MOVE, m.promotion, false);
        int score;
        if(first_search){
            score = -negamax(depth - 1, -beta, -alpha, ply + 1,true);
            first_search=false;
        }else{
            bool quite = captured_piece==-1 && m.promotion==-1;
            int reduction=0;
            if(quite && !is_in_check(Board.WHITES_MOVE) && !in_check && beta - alpha ==1 && depth>=3 &&move_number>=3){
                reduction=LMR_TABLE[depth][std::min(move_number,256)];
                reduction=std::min(reduction,depth-2);
            }
            score=-negamax(depth-1-reduction,-alpha-1,-alpha,ply+1,true);
            if( reduction>0 && score>alpha){
                score=-negamax(depth-1,-alpha-1,-alpha,ply+1,true);
                if(score>alpha && score<beta){
                    score = -negamax(depth-1,-beta,-alpha,ply+1,true);
                }
            }
        //     score = -negamax(depth-1,-alpha-1,-alpha,ply+1,true);
        //     if(score > alpha && score < beta){
        //         score = -negamax(depth - 1, -beta, -alpha, ply + 1,true);
        //     }
        }
        undo_move();
        if (score > best_score)
        {
            best_score = score;
            best_move = Move(m.from, m.to, m.promotion);
        }
        alpha = std::max(alpha, score);
        if (alpha >= beta)
        {
            if (captured_piece == -1 && m.promotion == -1)
            {
                KILLER_MOVES[ply][1] = KILLER_MOVES[ply][0];
                KILLER_MOVES[ply][0] = {m.from, m.to};
            }
            break;
        }
    }
    int flag = 0;
    if (best_score <= or_alpha)
    {
        flag = 2;
    }
    else if (best_score >= or_beta)
    {
        flag = 1;
    }
    else
    {
        flag = 0;
    }
    store(key, depth, best_score, flag, best_move);
    return best_score;
}

std::pair<Move, int> find_best_move(int depth)
{
    int best_score = -INF_SCORE;
    Move best_move("", "", -1);
    Move previos_best("", "", -1);
    PositionKey key = get_key();
    TTEntry tt_entry;
    bool has_tt = probe(key, tt_entry);
    Move tt_best_move("", "", -1);

    if (has_tt)
    {
        tt_best_move = tt_entry.best_move;
    }

    int alpha=-INF_SCORE;

    for (int i = 1; i <= depth; ++i)
    {
        std::vector<Move> moves = genrate_all_legal(Board.WHITES_MOVE);
        if (moves.empty())
        {
            return {Move("", "", -1), 0};
        }

        std::vector<int> scores;
        scores.reserve(moves.size());
        int score_idx=0;
        for(const auto& m : moves){
            scores[score_idx++]=move_ordering(m);
        }
        for(int i=0;i<moves.size();i++){
            pick_next(moves,scores,i);
        }

        // std::sort(moves.begin(), moves.end(),
        // [](const Move& a, const Move& b) {
        //     return move_ordering(a) > move_ordering(b);
        // });

        auto it_tt = std::find(moves.begin(), moves.end(), tt_best_move);
        if (it_tt != moves.end() && !tt_best_move.from.empty())
        {
            Move m = *it_tt;
            moves.erase(it_tt);
            moves.insert(moves.begin(), m);
        }

        auto it_pb = std::find(moves.begin(), moves.end(), previos_best);
        if (it_pb != moves.end() && !previos_best.from.empty())
        {
            Move m = *it_pb;
            moves.erase(it_pb);
            moves.insert(moves.begin(), m);
        }

        int asp_win=25;
        int alpha = i>1?best_score-asp_win:-INF_SCORE;
        int beta = i>1?best_score+asp_win:INF_SCORE;
        while (true){
            Move curr_best("", "", -1);
            int curr_best_score = -INF_SCORE;
            bool first_search=true;
            int or_alpha=alpha;
            for (const auto &m : moves)
            {
                std::string fromsq = m.from;
                std::string tosq = m.to;
                int score;
                int promotion = m.promotion;
                make_move(fromsq, tosq, Board.WHITES_MOVE, promotion, false);
                if(first_search){
                    score = -(negamax(i - 1, -beta, -alpha, 1,true));
                    first_search=false;
                }else{
                    score = -(negamax(i - 1, -alpha-1, -alpha, 1,true));
                    if(score>alpha && score<beta){
                        score=-(negamax(i - 1, -beta, -alpha, 1,true));
                    }
                }
                undo_move();
                if (score > curr_best_score)
                {
                    curr_best_score = score;
                    curr_best = Move(fromsq, tosq, promotion);
                }
                or_alpha=std::max(or_alpha,score);
                if(or_alpha>=beta)
                break;
            }
            if(curr_best_score<=alpha){
                alpha=std::max(-INF_SCORE,-alpha-asp_win);
                asp_win*=2;
                continue;
            }
            if(curr_best_score>=beta){
                beta=std::min(INF_SCORE,beta+asp_win);
                asp_win*=2;
                continue;
            }
            best_move = curr_best;
            best_score = curr_best_score;
            previos_best = best_move;
            break;
        }
    }
    return {best_move, best_score};
}
