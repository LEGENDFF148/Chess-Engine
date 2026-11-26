#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <cstdint>
#include <utility>

// Move structure to represent moves (fromsq, tosq, promotion)
struct Move {
    std::string from;
    std::string to;
    int promotion; // -1 if None, else piece id (WN..WQ, BN..BQ)

    Move() : from(""), to(""), promotion(-1) {}
    Move(const std::string& f, const std::string& t, int p = -1) : from(f), to(t), promotion(p) {}

    bool operator==(const Move& other) const {
        return from == other.from && to == other.to && promotion == other.promotion;
    }
    bool operator!=(const Move& other) const {
        return !(*this == other);
    }
};

// Transposition table entry (depth, score, flag, best_move)
struct TTEntry {
    int depth;
    int score;
    int flag;
    Move best_move;
};

// Position key for transposition table and repetition history
// Represents: (tuple(bitboard), WHITES_MOVE, tuple(CASTLING_RIGHTS), EN_PASANT)
struct PositionKey {
    std::array<uint64_t, 12> bitboard;
    bool WHITES_MOVE;
    std::array<bool, 4> CASTLING_RIGHTS;
    std::string EN_PASANT;

    bool operator==(const PositionKey& other) const {
        return bitboard == other.bitboard &&
               WHITES_MOVE == other.WHITES_MOVE &&
               CASTLING_RIGHTS == other.CASTLING_RIGHTS &&
               EN_PASANT == other.EN_PASANT;
    }
};

namespace std {
    template <>
    struct hash<PositionKey> {
        size_t operator()(const PositionKey& k) const {
            size_t h = 0;
            for (int i = 0; i < 12; ++i) {
                h ^= std::hash<uint64_t>()(k.bitboard[i]) + 0x9e3779b9 + (h << 6) + (h >> 2);
            }
            h ^= std::hash<bool>()(k.WHITES_MOVE) + 0x9e3779b9 + (h << 6) + (h >> 2);
            for (int i = 0; i < 4; ++i) {
                h ^= std::hash<bool>()(k.CASTLING_RIGHTS[i]) + 0x9e3779b9 + (h << 6) + (h >> 2);
            }
            h ^= std::hash<std::string>()(k.EN_PASANT) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };
}

// CONSTANTS
const int BOARD_SIZE = 64;
const uint64_t MASK_64 = 0xFFFFFFFFFFFFFFFFULL;

const int WP = 0;
const int WN = 1;
const int WB = 2;
const int WR = 3;
const int WQ = 4;
const int WK = 5;
const int BP = 6;
const int BN = 7;
const int BB = 8;
const int BR = 9;
const int BQ = 10;
const int BK = 11;

const int WKC = 0;
const int WQC = 1;
const int BKC = 2;
const int BQC = 3;

extern const std::string ranks;
extern const std::string files;

// STRUCTURES
extern const std::vector<std::pair<int, int>> ROOK_DIRECTIONS;
extern const std::vector<std::pair<int, int>> BISHOP_DIRECTIONS;
extern const std::vector<std::pair<int, int>> QUEEN_DIRECTIONS;

extern std::unordered_map<PositionKey, TTEntry> TT;
extern const std::vector<std::string> PIECE_NAMES;
extern const std::vector<std::string> CASTLING;
extern const std::vector<int> VALUES;

extern std::pair<std::string, std::string> KILLER_MOVES[64][2];

extern const std::vector<int> KNIGHT_PST;
extern const std::vector<int> PAWN_PST;
extern const std::vector<int> BISHOP_PST;
extern const std::vector<int> ROOK_PST;
extern const std::vector<int> QUEEN_PST;
extern const std::vector<int> KING_MG_PST;
extern const std::vector<int> KING_EG_PST;

extern const std::vector<std::vector<int>> PST_MG;
extern const std::vector<std::vector<int>> PST_EG;

#endif // CONSTANTS_H
