#include <iostream>
#include <iomanip>
#include <chrono>
#include <string>
#include <functional>

#include "engine/board.h"
#include "engine/constants.h"
#include "engine/evaluation.h"
#include "engine/fen.h"
#include "engine/move_execution.h"
#include "engine/game_status.h"
// #include "engine/search.cpp"
#include "engine/search.h"

using namespace std;
using namespace std::chrono;
// Forward declarations
void benchmark_evaluation();
void benchmark_move_generation();
void benchmark_position_key();
void benchmark_attack_detection();
void benchmark_make_unmake();
void benchmark_perft(int depth);
void benchmark_nps();
void benchmark_find_best_move(int depth);

void run_position(const string& name, const string& fen);

namespace {
    constexpr int BENCHMARK_MS = 750;

    volatile long long benchmark_sink = 0;

    void print_result(
        const string& name,
        long long operations,
        double seconds
    ) {
        cout << left << setw(30) << name
             << " | Operations: " << setw(12) << operations
             << " | Ops/sec: ";

        if (seconds > 0) {
            cout << fixed << setprecision(0)
                 << operations / seconds;
        }

        cout << '\n';
    }
}

// ============================================================
// RUN ALL BENCHMARKS FOR ONE POSITION
// ============================================================

void run_position(const string& name, const string& fen) {

    cout << "\n\n";
    cout << "============================================================\n";
    cout << "POSITION: " << name << '\n';
    cout << "============================================================\n";
    initialize_LMR();
    initialize_zobrist();
    Board.position_hash=calculate_hash();

    // load_fen(fen);
    // benchmark_evaluation();
    // load_fen(fen);
    // benchmark_move_generation();
    // load_fen(fen);
    // benchmark_position_key();
    // load_fen(fen);
    // benchmark_attack_detection();
    // load_fen(fen);
    // benchmark_make_unmake();
    load_fen(fen);
    benchmark_perft(4);
    load_fen(fen);
    benchmark_find_best_move(18);
    // load_fen(fen);
    // benchmark_nps();
}


// ============================================================
// 1. EVALUATION BENCHMARK
// ============================================================

void benchmark_evaluation() {

    cout << "\n[1] EVALUATION BENCHMARK\n";

    long long operations = 0;

    auto start = steady_clock::now();

    while (duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count() < BENCHMARK_MS) {

        benchmark_sink += classic_board_evaluation();
        operations++;
    }

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    print_result("Board evaluation", operations, seconds);

    cout << "Average time: "
         << fixed << setprecision(3)
         << (seconds * 1000000.0 / operations)
         << " microseconds\n";
}


// ============================================================
// 2. MOVE GENERATION BENCHMARK
// ============================================================

void benchmark_move_generation() {

    cout << "\n[2] MOVE GENERATION BENCHMARK\n";

    long long operations = 0;
    long long generated_moves = 0;

    auto start = steady_clock::now();

    while (duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count() < BENCHMARK_MS) {

        auto moves = genrate_all_legal(Board.WHITES_MOVE);

        generated_moves += moves.size();
        operations++;
    }

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    print_result("Move generation", operations, seconds);

    cout << "Total generated moves: " << generated_moves << '\n';

    cout << "Moves generated/sec: "
         << fixed << setprecision(0)
         << generated_moves / seconds << '\n';
}


// ============================================================
// 3. POSITION KEY / HASH BENCHMARK
// ============================================================

void benchmark_position_key() {

    cout << "\n[3] POSITION KEY BENCHMARK\n";

    long long operations = 0;

    auto start = steady_clock::now();

    while (duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count() < BENCHMARK_MS) {

        uint64_t key = get_position_key();

        size_t hash_value = hash<uint64_t>{}(key);

        benchmark_sink += static_cast<long long>(hash_value);

        operations++;
    }

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    print_result("Position key + hashing", operations, seconds);
}


// ============================================================
// 4. CHECK / ATTACK DETECTION BENCHMARK
// ============================================================

void benchmark_attack_detection() {

    cout << "\n[4] CHECK DETECTION BENCHMARK\n";

    long long operations = 0;

    auto start = steady_clock::now();

    while (duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count() < BENCHMARK_MS) {

        bool white_check = is_in_check(true);
        bool black_check = is_in_check(false);

        benchmark_sink += white_check + black_check;

        operations += 2;
    }

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    print_result("is_in_check()", operations, seconds);
}


// ============================================================
// 5. MAKE / UNMAKE BENCHMARK
// ============================================================

void benchmark_make_unmake() {

    cout << "\n[5] MAKE / UNMAKE BENCHMARK\n";

    auto moves = genrate_all_legal(Board.WHITES_MOVE);

    if (moves.empty()) {
        cout << "No legal moves available.\n";
        return;
    }

    long long operations = 0;

    auto start = steady_clock::now();

    while (duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count() < BENCHMARK_MS) {

        for (const Move& move : moves) {

            bool side = Board.WHITES_MOVE;

            if (!make_move(
                move.from_idx(),
                move.to_idx(),
                side,
                move.promotion(),
                false
            )) {
                continue;
            }

            operations++;

            if (undo_move()) {
                operations++;
            }
        }
    }

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    print_result("Make + undo operations", operations, seconds);

    cout << "Operations include successful make and undo calls.\n";
}


// ============================================================
// 6. PERFT BENCHMARK
// ============================================================

void benchmark_perft(int depth) {

    cout << "\n[6] PERFT BENCHMARK\n";

    auto start = steady_clock::now();

    long long nodes = perft(depth);

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    cout << "Depth: " << depth << '\n';
    cout << "Nodes: " << nodes << '\n';

    cout << "Time: "
         << fixed << setprecision(4)
         << seconds << " seconds\n";

    if (seconds > 0) {
        cout << "Perft NPS: "
             << fixed << setprecision(0)
             << nodes / seconds << '\n';
    }
}


// ============================================================
// 7. find best move bench
// ============================================================


void benchmark_find_best_move(int depth)
{
    cout << "\n[1] FIND BEST MOVE BENCHMARK\n";

    node = 0;

    auto start = chrono::high_resolution_clock::now();

    auto result = find_best_move(depth);

    auto end = chrono::high_resolution_clock::now();

    double seconds = duration<double>(end - start).count();

    long long searched_nodes = node;

    cout << "Search depth: " << depth << '\n';

    if (result.first.is_valid())
    {
        cout << "Best move: "
             << idx_to_sq(result.first.from_idx())
             << " -> "
             << idx_to_sq(result.first.to_idx());

        if (result.first.promotion() != -1)
        {
            cout << " (Promotion: "
                 << result.first.promotion() << ")";
        }

        cout << '\n';
    }
    else
    {
        cout << "Best move: None\n";
    }

    cout << "Evaluation score: " << result.second << '\n';

    cout << "Nodes searched: "
         << searched_nodes << '\n';

    cout << "Search time: "
         << fixed << setprecision(4)
         << seconds << " seconds\n";

    if (seconds > 0)
    {
        cout << "Search NPS: "
             << fixed << setprecision(0)
             << searched_nodes / seconds << '\n';
    }
}


// ============================================================
// 7. NPS BENCHMARK
// ============================================================

void benchmark_nps() {

    cout << "\n[7] NPS BENCHMARK (PERFT DEPTH 4)\n";

    constexpr int DEPTH = 4;
    constexpr int TEST_TIME_MS = 1500;

    long long total_nodes = 0;
    int iterations = 0;

    auto start = steady_clock::now();

    while (duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count() < TEST_TIME_MS) {

        total_nodes += perft(DEPTH);
        iterations++;
    }

    double seconds =
        duration<double>(steady_clock::now() - start).count();

    cout << "Depth: " << DEPTH << '\n';
    cout << "Iterations: " << iterations << '\n';
    cout << "Total nodes: " << total_nodes << '\n';

    cout << "Time: "
         << fixed << setprecision(3)
         << seconds << " seconds\n";

    cout << "NPS: "
         << fixed << setprecision(0)
         << total_nodes / seconds << '\n';
}