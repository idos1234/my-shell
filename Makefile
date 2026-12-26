
CC = gcc

# Directories
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = bin

# Compiler flags
CFLAGS = -Wall -Wextra -MMD -MP -std=gnu2x -g -O0
CPPFLAGS = -I$(INC_DIR)

# Executable
TARGET = my_shell
APP = $(BIN_DIR)/$(TARGET)

# Source files
SRCS = \
	$(SRC_DIR)/main.c \
	$(SRC_DIR)/parser.c \
	$(SRC_DIR)/executor.c \
	$(SRC_DIR)/command_struct.c \
	$(SRC_DIR)/autocomplete_struct.c

# Object files
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
DEPS = $(OBJS:.o=.d)

# Default target
all: $(APP)

# Link object files
$(APP): $(OBJS) | $(BIN_DIR)
	$(CC) -o $@ $(OBJS)

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Create directories
$(OBJ_DIR):
	mkdir -p $@

$(BIN_DIR):
	mkdir -p $@

# Run the shell
run: all
	./$(APP)

# Run valgrind
valgrind: all
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(APP)

# Clean generated files
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	rm -f *.o *.d $(TARGET)

# Prevent name collisions
.PHONY: all run valgrind clean

# Include automatically generated dependencies
-include $(DEPS)
