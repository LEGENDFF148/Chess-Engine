CXX ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -Wall -Wextra -DUSE_SSE2 -Wa,-IStockfish/src -I. -Iengine -IStockfish/src
LDFLAGS ?=
BUILD_DIR ?= build
ENGINE_SOURCES := $(sort $(wildcard engine/*.cpp))
STOCKFISH_NNUE_SOURCES := \
	Stockfish/src/attacks.cpp Stockfish/src/benchmark.cpp Stockfish/src/bitboard.cpp \
	Stockfish/src/evaluate.cpp Stockfish/src/memory.cpp Stockfish/src/misc.cpp \
	Stockfish/src/movegen.cpp Stockfish/src/movepick.cpp Stockfish/src/position.cpp \
	Stockfish/src/score.cpp Stockfish/src/search.cpp Stockfish/src/thread.cpp \
	Stockfish/src/timeman.cpp Stockfish/src/tt.cpp Stockfish/src/tune.cpp \
	Stockfish/src/uci.cpp Stockfish/src/ucioption.cpp Stockfish/src/syzygy/tbprobe.cpp \
	Stockfish/src/nnue/nnue_accumulator.cpp Stockfish/src/nnue/nnue_misc.cpp \
	Stockfish/src/nnue/network.cpp Stockfish/src/nnue/features/half_ka_v2_hm.cpp \
	Stockfish/src/nnue/features/full_threats.cpp Stockfish/src/nnue/features/pp_3wide.cpp \
	Stockfish/src/engine.cpp
ALL_SOURCES := $(ENGINE_SOURCES) $(STOCKFISH_NNUE_SOURCES)

ifeq ($(OS),Windows_NT)
EXEEXT := .exe
else
EXEEXT :=
CXXFLAGS += -pthread
endif

.PHONY: all engine tests bench clean

all: engine tests

engine: $(BUILD_DIR)/chess_engine$(EXEEXT)

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/chess_engine$(EXEEXT): main.cpp $(ALL_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o "$@" main.cpp $(ALL_SOURCES) $(LDFLAGS)

$(BUILD_DIR)/perft_test$(EXEEXT): Tests/test_perft.cpp $(ALL_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o "$@" $< $(ALL_SOURCES) $(LDFLAGS)

$(BUILD_DIR)/nnue_incremental_test$(EXEEXT): Tests/nnue_incremental_test.cpp $(ALL_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o "$@" $< $(ALL_SOURCES) $(LDFLAGS)

$(BUILD_DIR)/nnue_check$(EXEEXT): Tests/nnue_check.cpp $(ALL_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o "$@" $< $(ALL_SOURCES) $(LDFLAGS)

$(BUILD_DIR)/evaluation_test$(EXEEXT): Tests/test_evaluation.cpp $(ALL_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o "$@" $< $(ALL_SOURCES) $(LDFLAGS)

$(BUILD_DIR)/nps_benchmark$(EXEEXT): benchmark_main.cpp benchmark.cpp $(ALL_SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o "$@" benchmark_main.cpp benchmark.cpp $(ALL_SOURCES) $(LDFLAGS)

tests: $(BUILD_DIR)/perft_test$(EXEEXT) $(BUILD_DIR)/nnue_incremental_test$(EXEEXT) \
	$(BUILD_DIR)/nnue_check$(EXEEXT) \
	$(BUILD_DIR)/evaluation_test$(EXEEXT)

bench: engine $(BUILD_DIR)/nps_benchmark$(EXEEXT)
	@echo Running bench 10
ifeq ($(OS),Windows_NT)
	@cmd.exe /c "(echo bench 10&echo quit) | $(subst /,\,$(BUILD_DIR))\chess_engine.exe"
else
	@printf 'bench 10\nquit\n' | "$(BUILD_DIR)/chess_engine$(EXEEXT)"
endif

clean:
	rm -f "$(BUILD_DIR)/chess_engine$(EXEEXT)" "$(BUILD_DIR)/perft_test$(EXEEXT)" \
		"$(BUILD_DIR)/nnue_incremental_test$(EXEEXT)" \
		"$(BUILD_DIR)/nnue_check$(EXEEXT)" "$(BUILD_DIR)/evaluation_test$(EXEEXT)" \
		"$(BUILD_DIR)/nps_benchmark$(EXEEXT)"
