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

    int bishop_gain=evaluate_bishop_pair();
    int pawn_gain=pawn_structure();
    int mobility=mobility_gain();
    int king_gain=king_score();
    score+=bishop_gain+pawn_gain+mobility+king_gain;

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

int evaluate_bishop_pair(){
    int w_bishop=__builtin_popcountll(Board.bitboard[WB]);
    int b_bishop=__builtin_popcountll(Board.bitboard[BB]);
    int score=0;
    if(w_bishop>=2)
        score+=40;
    if(b_bishop>=2)
        score-=40;
    return score;
}

int pawn_structure(){
    uint64_t w_pwan=Board.bitboard[WP];
    uint64_t b_pawn=Board.bitboard[BP];
    int score=0;
    for(int i=0;i<8;i++){
        uint64_t file_mask = 0x0101010101010101ULL << i;
        int w_p_count=__builtin_popcountll(w_pwan & file_mask);
        int b_p_count=__builtin_popcountll(b_pawn & file_mask);
        if(w_p_count>1){
            score-=10*(w_p_count-1);
        }
        if(b_p_count>1){
            score+=10*(b_p_count-1);
        }
    }
    for (int i=0;i<64;i++){
        int bit=1ULL<<i;
        if(w_pwan & bit){
            int file=i%8;
            if((file>0 && w_pwan & bit>>1)||(file<7 &&w_pwan & bit<<1)){
                score+=10;
            }
        }
        if(b_pawn & bit){
            int file=i%8;
            if((file>0 && b_pawn & bit>>1)||(file<7 && b_pawn & bit<<1)){
                score-=10;
            }
        }
    }
    return score;
}

int mobility_gain(){
    int white_mobility=genrate_all_legal(true).size();
    int black_mobility=genrate_all_legal(false).size();
    return (white_mobility-black_mobility)*2;
}

int king_safety(bool is_white){
    uint64_t king = Board.bitboard[is_white?WK:BK];
    int score=0;
    if(__builtin_ctzll(king)==0)
        return 0;
    int k_idx=__builtin_ctzll(king);
    int rank=k_idx/8;
    int file=k_idx%8;
    int dir = is_white?1:-1;
    for(int df = -1 ; df<2;df++){
        int new_r=rank+dir;
        int new_f=file+df;
        if(new_f>=8||new_r>=8||new_f<0||new_r<0)
            continue;
        int target=new_r*8+new_f;
        int piece=get_piece_at_square(index_to_square(target));
        int k_p = is_white?WP:BP;
        if(piece==k_p){
            score+=10;
        }
    }
    uint64_t attack = attacks(!is_white);
    for(int i=-1;i<=1;i++){
        for(int j=-1;j<=1;j++){
            int new_r=rank+i;
            int new_f=file+j;
            if(new_f>=8||new_r>=8||new_f<0||new_r<0)
                continue;
            uint64_t bit= 1ULL<<(new_r*8+new_f);
            if(attack & bit)
                score-=5;
        }
    }
    return score;
}

int king_score(){
    return king_safety(true)-king_safety(false);
}