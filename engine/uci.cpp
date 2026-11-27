//IMPORTS
#include "uci.h"
#include <map>
#include <algorithm>

//FUNCTION
void uci_loop() {
    std::string command;
    while (std::getline(std::cin, command)) {
        size_t first = command.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            continue;
        }
        size_t last = command.find_last_not_of(" \t\r\n");
        command = command.substr(first, last - first + 1);

        if (command == "uci") {
            std::cout << "id name MyPythonChess" << std::endl;
            std::cout << "id author Ranjeet" << std::endl;
            std::cout << "uciok" << std::endl;
        } else if (command == "isready") {
            std::cout << "readyok" << std::endl;
        } else if (command == "ucinewgame") {
            handle_newgame();
        } else if (command.compare(0, 8, "position") == 0) {
            handle_position(command);
        } else if (command.compare(0, 2, "go") == 0) {
            handle_go();
        } else if (command == "quit") {
            break;
        }
    }
}

void handle_position(const std::string& command) {
    std::istringstream iss(command);
    std::vector<std::string> parts;
    std::string token;
    while (iss >> token) {
        parts.push_back(token);
    }
    if (parts.size() < 2) {
        return;
    }
    size_t move_index = 0;
    if (parts[1] == "startpos") {
        load_fen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
        );
        move_index = (parts.size() > 2 && parts[2] == "moves") ? 3 : parts.size();
    } else if (parts[1] == "fen") {
        auto it = std::find(parts.begin(), parts.end(), "fen");
        size_t fen_index = std::distance(parts.begin(), it) + 1;
        auto it_moves = std::find(parts.begin(), parts.end(), "moves");
        std::string fen = "";
        if (it_moves != parts.end()) {
            move_index = std::distance(parts.begin(), it_moves);
            for (size_t idx = 2; idx < move_index; ++idx) {
                if (idx > 2) fen += " ";
                fen += parts[idx];
            }
            move_index += 1;
        } else {
            for (size_t idx = fen_index; idx < parts.size(); ++idx) {
                if (idx > fen_index) fen += " ";
                fen += parts[idx];
            }
            move_index = parts.size();
        }
        load_fen(fen);
    } else {
        return;
    }

    auto it_moves = std::find(parts.begin(), parts.end(), "moves");
    if (it_moves != parts.end()) {
        for (size_t idx = move_index; idx < parts.size(); ++idx) {
            std::string i = parts[idx];
            std::string fromsq = i.substr(0, 2);
            std::string tosq = i.substr(2, 2);
            int promotion = -1;
            if (i.length() == 5) {
                char p = i[4];
                if (Board.WHITES_MOVE) {
                    if (p == 'q') promotion = WQ;
                    else if (p == 'r') promotion = WR;
                    else if (p == 'b') promotion = WB;
                    else if (p == 'n') promotion = WN;
                } else {
                    if (p == 'q') promotion = BQ;
                    else if (p == 'r') promotion = BR;
                    else if (p == 'b') promotion = BB;
                    else if (p == 'n') promotion = BN;
                }
            }
            std::cerr << "From: " << fromsq << " To: " << tosq << std::endl;
            bool sucess = make_move(fromsq, tosq, Board.WHITES_MOVE, promotion, true);
            if (!sucess) {
                std::cerr << "ERROR: Invalid UCI move: " << i << std::endl;
                return;
            }
        }
    }
}

void handle_go() {
    auto result = find_best_move(8);
    Move best_move = result.first;
    int best_score = result.second;
    if (best_move.from.empty()) {
        std::cout << "bestmove 0000" << std::endl;
        return;
    }
    std::map<int, std::string> PROMOTION_TO_UCI = {
        {WQ, "q"}, {WR, "r"}, {WB, "b"}, {WN, "n"},
        {BQ, "q"}, {BR, "r"}, {BB, "b"}, {BN, "n"}
    };
    std::string fromsq = best_move.from;
    std::string tosq = best_move.to;
    int promotion = best_move.promotion;
    std::string promotion_char = (promotion != -1 && PROMOTION_TO_UCI.count(promotion)) ? PROMOTION_TO_UCI[promotion] : "";
    std::cerr << "ENGINE BEST MOVE: (" << fromsq << ", " << tosq << ", " << promotion << ")" << std::endl;
    std::cout << "bestmove " << fromsq << tosq << promotion_char << std::endl;
}

void handle_newgame() {
    load_fen(
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
    );
}
