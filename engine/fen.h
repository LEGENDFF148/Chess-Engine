#ifndef FEN_H
#define FEN_H

//IMPORTS
#include "constants.h"
#include "board.h"
#include <string>

//FUNCTIONS
void load_fen(const std::string& fen);
std::string genrate_fen();

#endif // FEN_H
