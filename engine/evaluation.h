#ifndef EVALUATION_H
#define EVALUATION_H

//IMPORTS
#include "constants.h"
#include "board.h"
#include "move_execution.h"

//FUNCTIONS
extern int classic_board_evaluation();
int get_game_phase();
int evaluate_bishop_pair();
int pawn_structure();
int mobility_gain();
int king_safety(bool is_white);
int king_score();

#endif // EVALUATION_H
