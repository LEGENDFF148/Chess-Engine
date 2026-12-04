//IMPORTS
#include "transposition.h"
#include <algorithm>
#ifdef __AVX2__
#include <immintrin.h>
#endif

namespace {
std::unique_ptr<TTSlot[]> tt_slots;
size_t tt_size = 0;
}

uint64_t get_key() {
    return get_position_key();
}

//functiopns
bool probe(uint64_t key, TTEntry& entry) {
    if (tt_size == 0) return false;
    TTSlot& slot = tt_slots[key & (tt_size - 1)];
    const uint64_t data = slot.data.load(std::memory_order_relaxed);
    const uint64_t keyx = slot.keyx.load(std::memory_order_relaxed);
    if ((keyx ^ data) != key) return false;
    const int32_t score = static_cast<int32_t>(data & 0xFFFFFFFFu);
    const uint16_t packed_move = static_cast<uint16_t>((data >> 32) & 0xFFFFu);
    const int8_t depth = static_cast<int8_t>((data >> 48) & 0xFFu);
    const uint8_t flag_age = static_cast<uint8_t>((data >> 56) & 0xFFu);
    const int flag = flag_age & 3;
    if (flag == TT_NONE) return false;
    entry.key = key;
    entry.score = score;
    entry.packed_move = packed_move;
    entry.depth = depth;
    entry.flag_age = flag_age;
    return true;
}

void store(uint64_t key, int depth, int score, int flag, const Move& best_move) {
    if (tt_size == 0) resize_tt(64);
    TTSlot& slot = tt_slots[key & (tt_size - 1)];
    const uint64_t old_data = slot.data.load(std::memory_order_relaxed);
    const uint64_t old_keyx = slot.keyx.load(std::memory_order_relaxed);
    const bool same_key = (old_keyx ^ old_data) == key;
    const int slot_flag = same_key ? static_cast<int>((old_data >> 56) & 3u) : TT_NONE;
    const int8_t slot_depth = static_cast<int8_t>((old_data >> 48) & 0xFFu);
    const uint8_t old_flag_age = same_key
        ? static_cast<uint8_t>((old_data >> 56) & 0xFFu)
        : 0;
    const uint8_t slot_age = old_flag_age >> 2;
    const uint16_t old_move = static_cast<uint16_t>((old_data >> 32) & 0xFFFFu);
    bool replace = slot_flag == TT_NONE;
    if (!replace && same_key) {
        replace = flag == TT_EXACT ||
                  depth >= slot_depth ||
                  slot_age != TT_AGE;
    } else if (!replace) {
        replace = slot_age != TT_AGE || depth >= slot_depth;
    }
    if (replace) {
        uint16_t packed = pack_move(best_move);
        if (packed == 0xFFFF && same_key && old_move != 0xFFFF) {
            packed = old_move;
        }
        const int8_t stored_depth = static_cast<int8_t>(std::max(-1, std::min(depth, 127)));
        const uint8_t flag_age = static_cast<uint8_t>((flag & 3) | ((TT_AGE & 63) << 2));
        uint64_t data = static_cast<uint32_t>(score);
        data |= static_cast<uint64_t>(packed) << 32;
        data |= static_cast<uint64_t>(static_cast<uint8_t>(stored_depth)) << 48;
        data |= static_cast<uint64_t>(flag_age) << 56;
        slot.data.store(data, std::memory_order_relaxed);
        slot.keyx.store(key ^ data, std::memory_order_relaxed);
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

void new_tt_generation() {
    TT_AGE = (TT_AGE + 1) & 63;
}

void clear() {
    if (tt_slots) {
        for (size_t i = 0; i < tt_size; ++i) {
            tt_slots[i].data.store(0, std::memory_order_relaxed);
            tt_slots[i].keyx.store(0, std::memory_order_relaxed);
        }
    }
    TT_AGE = 0;
}

void resize_tt(size_t megabytes) {
    size_t bytes = megabytes * 1024ULL * 1024ULL;
    size_t entries = bytes / sizeof(TTSlot);
    size_t power_two = 1;
    while (power_two * 2 <= entries) power_two *= 2;
    if (power_two < 1024) power_two = 1024;
    tt_slots = std::make_unique<TTSlot[]>(power_two);
    tt_size = power_two;
    TT_AGE = 0;
}

void prefetch_tt(uint64_t hash) {
#ifdef __AVX2__
    if (tt_size != 0) {
        const size_t idx = hash & (tt_size - 1);
        _mm_prefetch(reinterpret_cast<const char*>(&tt_slots[idx]), _MM_HINT_T0);
    }
#else
    (void)hash;
#endif
}
