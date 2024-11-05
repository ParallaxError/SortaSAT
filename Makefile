CC = g++
CFLAGS = -std=c++17 -Wall -Wextra -g3 -O0 -I./src

SRC_DIR = src
LIB_DIR = lib
SOLVERS_DIR = ${SRC_DIR}/solvers
BUILD_DIR = bin

SRCS = $(wildcard $(SRC_DIR)/*.cpp) $(wildcard $(SOLVERS_DIR)/*.cpp) $(wildcard ${LIB_DIR}/*.cpp)
OBJS = $(patsubst %.cpp, $(BUILD_DIR)/%.o, $(notdir $(SRCS)))
TARGET = sat_solver

all: build

build: ${OBJS}
	$(CXX) $(CFLAGS) -o ${TARGET} $(OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SOLVERS_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(LIB_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir $(BUILD_DIR)

clean:
	del /Q $(BUILD_DIR)\*.o
	rmdir /S /Q $(BUILD_DIR)
	del /Q $(TARGET).exe