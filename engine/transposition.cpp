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
    if (it == TT.end() || depth >= it->second.depth || flag == 0) {
        TT[key] = {depth, score, flag, best_move};
    }
}

void clear() {
    TT.clear();
}
