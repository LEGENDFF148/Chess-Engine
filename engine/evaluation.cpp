//IMPORTS
#include "evaluation.h"
#include <algorithm>

//FUNCTIONS
int classic_board_evaluation() {
    int mg_score = 0;
    int eg_score = 0;
    int phase = get_game_phase();
    for (int i = 0; i < 12; ++i) {
        uint64_t board = Board.bitboard[i];
        while (board) {
            int idx;
            int white_b=0;
            int black_b=0;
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

            if(piece_type==WB){
                white_b++;
            }else if (piece_type==BB){
                black_b++;
            }
            if(white==2){
                mg_score+=40;
                eg_score+=40
            }else if (black_b==2){
                mg_score+=40;
                eg_score+=40
            }
            int p_col=Board.WHITES_MOVE?WP:BP;
            if ( piece_type==p_col){
                int frnd=0;
                int d_pawn=0;
                if((idx-1)>>8 == idx>>8){
                    frnd=Board.bitboard[piece_type] & 1<<(idx-1);
                }
                if((idx+1)>>8 == idx>>8){
                    frnd=Board.bitboard[piece_type] & 1<<(idx+1);
                }
                if(frnd!=0){
                    mg_score+=(Board.WHITES_MOVE?20:-20);
                    eg_score+=(Board.WHITES_MOVE?20:-20);
                }
                int d1 = idx-8>=0?idx-8:-1;
                int d2 = idx-8>=0?idx+8:-1;
                if(d1!=-1 && Board.bitboard[piece_type] & 1<<(d1)){
                    mg_score+=(Board.WHITES_MOVE?-10:10);
                    eg_score+=(Board.WHITES_MOVE?-10:10);
                }
                if(d2!=-1 && Board.bitboard[piece_type] & 1<<(d2)){
                    mg_score+=(Board.WHITES_MOVE?-10:10);
                    eg_score+=(Board.WHITES_MOVE?-10:10);
                }
            }
        }
    }
    
    int score = (mg_score * phase + eg_score * (24 - phase)) / 24;
    
    if (!Board.WHITES_MOVE) {
        score = -score;
    }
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