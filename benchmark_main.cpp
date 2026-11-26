#include <iostream>
#include <string>

// Benchmark function declarations
void benchmark_evaluation();
void benchmark_move_generation();
void benchmark_position_key();
void benchmark_attack_detection();
void benchmark_make_unmake();
void benchmark_perft(int depth);
void benchmark_nps();

void run_position(const std::string& name, const std::string& fen);

int main() {
    const std::string start_fen =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    const std::string middlegame_fen =
        "r1bq1rk1/ppp2ppp/2np1n2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQ1RK1 w - - 0 8";

    const std::string endgame_fen =
        "8/5pk1/6p1/3p4/3P4/5PK1/8/8 w - - 0 1";

    run_position("STARTING POSITION", start_fen);
    run_position("MIDDLEGAME POSITION", middlegame_fen);
    run_position("ENDGAME POSITION", endgame_fen);

    std::cout << "\n============================================\n";
    std::cout << "         ALL BENCHMARKS COMPLETED\n";
    std::cout << "============================================\n";

    return 0;
}