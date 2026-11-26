#ifndef TRANSPOSITION_H
#define TRANSPOSITION_H

//IMPORTS
#include "board.h"
#include "constants.h"

//help_function
PositionKey get_key();

//functiopns
bool probe(const PositionKey& key, TTEntry& entry);
void store(const PositionKey& key, int depth, int score, int flag, const Move& best_move);
void clear();

#endif // TRANSPOSITION_H
