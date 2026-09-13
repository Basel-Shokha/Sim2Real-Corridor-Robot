CXX ?= g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -pedantic
OPENMP_FLAG = -fopenmp

ifeq ($(OS),Windows_NT)
    BIN_EXT = .exe
    LDFLAGS = -lws2_32 -lpthread
    RAYLIB_FLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
    RM = del /Q /F
else
    BIN_EXT =
    LDFLAGS = -pthread
    RAYLIB_FLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RM = rm -f
endif

TRAIN_BIN = train$(BIN_EXT)
BENCH_BIN = benchmark$(BIN_EXT)
EXPORT_BIN = export_weights$(BIN_EXT)
VISUAL_BIN = visualizer$(BIN_EXT)

HEADERS = Types.hpp SimConfig.hpp Raycast.hpp Track.hpp Brain.hpp Robot.hpp

.PHONY: all visual train benchmark export clean

all: $(TRAIN_BIN) $(BENCH_BIN) $(EXPORT_BIN) $(VISUAL_BIN)

$(TRAIN_BIN): train.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $(OPENMP_FLAG) train.cpp -o $(TRAIN_BIN) $(LDFLAGS)

$(BENCH_BIN): benchmark.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) benchmark.cpp -o $(BENCH_BIN)

$(EXPORT_BIN): export_weights.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) export_weights.cpp -o $(EXPORT_BIN)

$(VISUAL_BIN): visualizer.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) visualizer.cpp -o $(VISUAL_BIN) $(RAYLIB_FLAGS)

train: $(TRAIN_BIN)
	./$(TRAIN_BIN)

benchmark: $(BENCH_BIN)
	./$(BENCH_BIN)

export: $(EXPORT_BIN)
	./$(EXPORT_BIN) best_robot_model.txt weights.h

visual: $(VISUAL_BIN)
	./$(VISUAL_BIN)

clean:
	$(RM) $(TRAIN_BIN) $(BENCH_BIN) $(EXPORT_BIN) $(VISUAL_BIN) weights.h benchmark_results.csv training_log.csv *.o *.exe