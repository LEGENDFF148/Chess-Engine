#ifndef TRANSPOSITION_H
#define TRANSPOSITION_H

//IMPORTS
#include "board.h"
#include "constants.h"

//Initialization
constexpr int MATE_SCORE =  100000;

//help_function
PositionKey get_key();

//functiopns
bool probe(const PositionKey& key, TTEntry& entry);
void store(const PositionKey& key, int depth, int score, int flag, const Move& best_move);
int score_from_tt(int score,int ply);
int score_to_tt(int score,int ply);
void clear();

#endif // TRANSPOSITION_H
