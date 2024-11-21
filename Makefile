CC = g++
CFLAGS = -std=c++17 -Wall -Wextra -O3 -march=native -mtune=native -I./src

SRC_DIR = src
LIB_DIR = lib
SOLVERS_DIR = ${SRC_DIR}/solvers
BUILD_DIR = bin

SRCS = $(wildcard $(SRC_DIR)/*.cpp) $(wildcard $(SOLVERS_DIR)/*.cpp) $(wildcard ${LIB_DIR}/*.cpp)
OBJS = $(patsubst %.cpp, $(BUILD_DIR)/%.o, $(notdir $(SRCS)))
TARGET = sat_solver

all: build

run: build
	rm -rf ./bin
	cd sat-eval; time ./g-test simple out-dir ../sat_solver

build: ${OBJS}
	$(CC) $(CFLAGS) -o ${TARGET} $(OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SOLVERS_DIR)/%.cpp | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(LIB_DIR)/%.cpp | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir $(BUILD_DIR)

clean:
	del /Q $(BUILD_DIR)\*.o
	rmdir /S /Q $(BUILD_DIR)
	del /Q $(TARGET).exe