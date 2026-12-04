#include "nnue.h"

#include "fen.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <string>

#include "attacks.h"
#include "evaluate.h"
#include "nnue/network.h"
#include "nnue/nnue_accumulator.h"
#include "nnue/nnue_misc.h"
#include "position.h"

namespace {
using Stockfish::Eval::NNUE::AccumulatorCaches;
using Stockfish::Eval::NNUE::AccumulatorStack;
using Stockfish::Eval::NNUE::EvalFile;
using Stockfish::Eval::NNUE::Network;

std::shared_mutex network_mutex;
std::unique_ptr<Network> network;
std::uint64_t network_generation = 0;
std::once_flag stockfish_initialization;

thread_local std::unique_ptr<AccumulatorCaches> accumulator_caches;
thread_local std::unique_ptr<AccumulatorStack> accumulator_stack;
thread_local std::uint64_t cached_network_generation = 0;

void initialize_stockfish() {
    std::call_once(stockfish_initialization, [] {
        Stockfish::Attacks::init();
        Stockfish::Position::init();
    });
}

bool load_network(const char* path, std::string& error) {
    if (path == nullptr || path[0] == '\0') {
        error = "network path is empty";
        return false;
    }

    auto candidate = std::make_unique<Network>();
    EvalFile eval_file;
    candidate->load(std::filesystem::path{}, std::filesystem::path(path), eval_file);
    if (!eval_file.current.has_value()) {
        error = "Stockfish could not load a compatible network from " + std::string(path);
        return false;
    }

    std::unique_lock<std::shared_mutex> lock(network_mutex);
    network = std::move(candidate);
    ++network_generation;
    return true;
}
}

bool NNUE_USE = true;
char NNUE_EVAL_FILE[260] = "nn-1a298aa575a0.nnue";

bool nnue_load(const char* path) {
    std::string error;
    if (!load_network(path, error)) {
        std::cerr << "NNUE load failed: " << error << '\n';
        return false;
    }

    const std::size_t length = std::strlen(path);
    if (length < sizeof(NNUE_EVAL_FILE)) {
        std::memcpy(NNUE_EVAL_FILE, path, length + 1);
    }
    return true;
}

void nnue_initialize() {
    initialize_stockfish();

    const std::array<const char*, 4> paths = {
        NNUE_EVAL_FILE,
        "Stockfish/src/nn-1a298aa575a0.nnue",
        "../Stockfish/src/nn-1a298aa575a0.nnue",
        "../../Stockfish/src/nn-1a298aa575a0.nnue"
    };
    for (const char* path : paths) {
        std::string error;
        if (load_network(path, error)) {
            const std::size_t length = std::strlen(path);
            if (length < sizeof(NNUE_EVAL_FILE)) {
                std::memcpy(NNUE_EVAL_FILE, path, length + 1);
            }
            return;
        }
    }

    std::cerr << "Stockfish NNUE network unavailable; using classical evaluation. "
                 "Set EvalFile to the path of a compatible .nnue network.\n";
}

bool nnue_ready() {
    std::shared_lock<std::shared_mutex> lock(network_mutex);
    return network != nullptr;
}

int nnue_evaluate() {
    initialize_stockfish();

    std::shared_lock<std::shared_mutex> lock(network_mutex);
    if (network == nullptr) {
        throw std::runtime_error("Stockfish NNUE evaluation requested without a loaded network");
    }

    if (cached_network_generation != network_generation) {
        accumulator_caches = std::make_unique<AccumulatorCaches>(*network);
        cached_network_generation = network_generation;
    }

    if (!accumulator_stack) {
        accumulator_stack = std::make_unique<AccumulatorStack>();
    }
    accumulator_stack->reset();

    Stockfish::StateInfo state;
    Stockfish::Position position;
    const auto position_error = position.set(genrate_fen(), false, &state);
    if (position_error.has_value()) {
        throw std::runtime_error("Stockfish NNUE could not parse engine position: "
                                 + std::string(position_error->what()));
    }

    Stockfish::Value score;
    if (position.checkers()) {
        const auto output = network->evaluate(position, *accumulator_stack,
                                              *accumulator_caches);
        score = std::get<0>(output) + std::get<1>(output);
    } else {
        score = Stockfish::Eval::evaluate(*network, position, *accumulator_stack,
                                         *accumulator_caches, Stockfish::VALUE_ZERO);
    }
    return static_cast<int>(score);
}
