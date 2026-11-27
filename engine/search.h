#ifndef SEARCH_H
#define SEARCH_H

//IMPORTS
#include "move_execution.h"
#include "transposition.h"
#include "evaluation.h"
#include "board.h"
#include "game_status.h"
#include "constants.h"
#include <utility>

extern int node;
const int INF_SCORE = 1000000000;

//FUNCTIONS
void initialize_LMR();
int negamax(int depth, int alpha = -INF_SCORE, int beta = INF_SCORE, int ply = 0,bool allow_null=true);
int move_ordering(const Move& move);
std::pair<Move, int> find_best_move(int depth = 64);

#endif // SEARCH_H
