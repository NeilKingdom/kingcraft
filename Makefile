CXX := g++
PROFILE ?= DEBUG

SRC_DIR := src
INC_DIR := include
OBJ_DIR := build/obj
TGT_DIR := build/target

SRCS := $(wildcard $(SRC_DIR)/*.cpp)
OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

CXXFLAGS_DEBUG := -ggdb -O0 -fno-builtin -DDEBUG
CXXFLAGS_RELEASE := -Ofast

INCLUDES += -I$(INC_DIR) -Ilib/ezc/include -Ilib/quikmafs/include -Ivendor/imgui -Ivendor/imgui/backends
CXXFLAGS += $(CXXFLAGS_$(PROFILE)) -std=c++20 -Wall -Wextra
LDFLAGS += -L/usr/lib/imc -Lvendor/imgui/build/target -l:imgui.a -limc -lX11 -lGL -lGLEW
LDFLAGS += -Wl,-rpath,/usr/lib/imc

BIN := $(TGT_DIR)/kingcraft

# Default goal
all: $(BIN)

# Clean obj files and binary
clean:
	rm -rf $(OBJ_DIR)/*
	rm -rf $(TGT_DIR)/*

# Clean -> build
rebuild: clean all

# Create dependent build directories
prebuild:
	mkdir -p $(OBJ_DIR)
	mkdir -p $(TGT_DIR)

# Binary goal
$(BIN): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

# Intermediate obj files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | prebuild
	$(CXX) $(INCLUDES) $(CXXFLAGS) -c $< -o $@

.PHONY: all clean rebuild prebuild
