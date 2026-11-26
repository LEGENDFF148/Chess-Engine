#ifndef MOVE_GENERATION_H
#define MOVE_GENERATION_H

//IMPORTS
#include "constants.h"
#include "board.h"
#include <vector>
#include <string>

typedef uint64_t (*MoveGenFunc)(int, bool);
extern MoveGenFunc MOVE_GENERATORS[12];

//HELP_FUNCTION
uint64_t pseudomove_sliding(int sq_index, const std::vector<std::pair<int, int>>& directions, bool is_white);
uint64_t pseudomove_attack(int sq_idx, const std::vector<std::pair<int, int>>& directions);

//FUNCTIONS
uint64_t pseudomove_knight(int sq_idx, bool is_white);
uint64_t pseudomove_king(int sq_idx, bool is_white);
uint64_t pseudomove_rook(int sq_idx, bool is_white);
uint64_t pseudomove_bishop(int sq_idx, bool is_white);
uint64_t pseudomove_queen(int sq_idx, bool is_white);
uint64_t pseudomove_pawn(int sq_idx, bool is_white);

uint64_t attack_knight(bool is_white);
uint64_t attack_king(bool is_white);
uint64_t attack_rook(bool is_white);
uint64_t attack_bishop(bool is_white);
uint64_t attack_queen(bool is_white);
uint64_t attack_pawn(bool is_white);

bool is_pseudolegal(const std::string& fromsq, const std::string& tosq, bool is_white);
uint64_t attacks(bool is_white);

#endif // MOVE_GENERATION_H
