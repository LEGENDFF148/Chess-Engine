#ifndef MOVE_EXECUTION_H
#define MOVE_EXECUTION_H

//IMPORTS
#include "constants.h"
#include "board.h"
#include "move_generation.h"
#include <map>
#include <vector>
#include <string>

//HELPFUNCTION
std::map<int, uint64_t> get_enemy_bitmask(bool is_white);

//FUNCTIONS
bool make_move(const std::string& fromsq, const std::string& tosq, bool is_white, int promotion = -1, bool validate = true);
bool undo_move();
void make_null_move(NullMoveState &state);
void undo_null_move(const NullMoveState &state);
bool is_legal(const std::string& fromsq, const std::string& tosq, bool is_white, int promotion = -1, bool validate = true);
std::vector<Move> genrate_all_legal(bool is_white);
std::vector<Move> genrate_all_captures(bool is_white);
long long perft(int depth);
// void debug_move_generation(bool is_white = true);

#endif // MOVE_EXECUTION_H
