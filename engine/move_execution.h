#ifndef MOVE_EXECUTION_H
#define MOVE_EXECUTION_H

//IMPORTS
#include "constants.h"
#include "board.h"
#include "move_generation.h"
#include <map>
#include <stdexcept>
#include <vector>
#include <string>

class MoveList {
public:
    static constexpr size_t CAPACITY = 256;

    void push_back(const Move& move) {
        if (count_ == moves_.size()) {
            throw std::length_error("MoveList capacity exceeded");
        }
        moves_[count_++] = move;
    }

    bool empty() const { return count_ == 0; }
    size_t size() const { return count_; }
    Move operator[](size_t idx) const { return moves_[idx]; }

private:
    std::array<Move, CAPACITY> moves_{};
    size_t count_ = 0;
};

//HELPFUNCTION
void verify_hash();
std::array<uint64_t, 64> get_enemy_bitmask(bool is_white);

//FUNCTIONS
bool make_move(int from_idx, int to_idx, bool is_white, int promotion = -1, bool validate = true);
bool undo_move();
void make_null_move(NullMoveState &state);
void undo_null_move(const NullMoveState &state);
// bool is_legal(int from_idx, int to_idx, bool is_white, int promotion = -1, bool validate = true);
std::vector<Move> genrate_all_legal(bool is_white);
std::vector<Move> genrate_all_captures(bool is_white);
MoveList genrate_all_legal_list(bool is_white);
MoveList genrate_all_captures_list(bool is_white);
long long perft(int depth);
// void debug_move_generation(bool is_white = true);

#endif // MOVE_EXECUTION_H
