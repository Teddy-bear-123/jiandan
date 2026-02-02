CC = cc
CXX = clang++
CFLAGS = -std=c11 -Wall -Werror -pedantic
CXXFLAGS = -std=c++23 -Wall -Werror -pedantic
DEBUG_FLAGS = -DDEBUG -O0 -g -fsanitize=address
RELEASE_FLAGS = -DNDEBUG

config ?= debug

ifeq ($(config), debug)
	CFLAGS += $(DEBUG_FLAGS)
	CXXFLAGS += $(DEBUG_FLAGS)
else 
	CFLAGS += $(RELEASE_FLAGS)
	CXXFLAGS += $(RELEASE_FLAGS)
endif

SB_DIR = sb.h
BUILD_DIR = build
TEST_DIR = test

$(shell mkdir -p $(BUILD_DIR))

.PHONY: all clean sb sb_objects objects tests sb_test

# no tests for now ig
all: sb objects tests

sb: $(BUILD_DIR)/sb_c $(BUILD_DIR)/sb_cpp


$(BUILD_DIR)/sb_c: $(SB_DIR)/sb.c $(SB_DIR)/sb.h
	$(CC) $(CFLAGS) -I$(SB_DIR) $< -o $@

$(BUILD_DIR)/sb_cpp: $(SB_DIR)/sb.cpp $(SB_DIR)/sb.h
	$(CXX) $(CXXFLAGS) -I$(SB_DIR) $< -o $@

objects: sb_objects

sb_objects: $(BUILD_DIR)/sb.o $(BUILD_DIR)/sb_cpp.o

$(BUILD_DIR)/sb.o: $(SB_DIR)/sb.c $(SB_DIR)/sb.h
	$(CC) $(CFLAGS) -I. -c $< -o $@

$(BUILD_DIR)/sb_cpp.o: $(SB_DIR)/sb.cpp $(SB_DIR)/sb.h
	$(CXX) $(CXXFLAGS) -I. -c $< -o $@

tests: sb_test

sb_test: $(BUILD_DIR)/sb_test

$(BUILD_DIR)/sb_test: $(TEST_DIR)/sb.c $(SB_DIR)/sb.h
	$(CC) $(CFLAGS) -I$(SB_DIR) $(TEST_DIR)/sb.c -o $@

clean:
	rm -rf $(BUILD_DIR)
