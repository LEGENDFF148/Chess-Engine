#ifndef EVALUATION_H
#define EVALUATION_H

//IMPORTS
#include "constants.h"
#include "board.h"
#include "move_execution.h"

struct EvaluationOptions {
    bool use_nnue = true;
    char eval_file[260] = "nn-1a298aa575a0.nnue";
    int pawn_weight = 102;
    int bishop_weight = 98;
    int activity_weight = 101;
    int rook_weight = 98;
    int threats_weight = 100;
    int space_weight = 99;
    int king_safety_weight = 100;
};

extern EvaluationOptions EVALUATION_OPTIONS;

//FUNCTIONS
extern int classic_board_evaluation();
int fast_board_evaluation(int alpha = -1000000000, int beta = 1000000000);
void init_incr_evaluation();
void ensure_incremental_evaluation();
void adjust_incremental_evaluation(int piece, int square, int direction);
int get_game_phase();
int evaluate_bishop_pair();
int pawn_structure();
int mobility_gain();
int king_safety(bool is_white);
int king_score();

#endif // EVALUATION_H
