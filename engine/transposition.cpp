//IMPORTS
#include "transposition.h"

//help_function
PositionKey get_key() {
    return get_position_key();
}

//functiopns
bool probe(const PositionKey& key, TTEntry& entry) {
    auto it = TT.find(key);
    if (it != TT.end()) {
        entry = it->second;
        return true;
    }
    return false;
}

void store(const PositionKey& key, int depth, int score, int flag, const Move& best_move) {
    auto it = TT.find(key);
    if (it == TT.end() || depth >= it->second.depth) {
        TT[key] = {depth, score, flag, best_move};
    }
}

int score_to_tt(int score, int ply)
{
    if (score > MATE_SCORE - 1000)
        return score + ply;
    if (score < -MATE_SCORE + 1000)
        return score - ply;
    return score;
}

int score_from_tt(int score, int ply)
{
    if (score > MATE_SCORE - 1000)
        return score - ply;
    if (score < -MATE_SCORE + 1000)
        return score + ply;
    return score;
}

void clear() {
    TT.clear();
}
