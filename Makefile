#
# Makefile for Marble Game
#
# Supports Linux and macOS
#

# Detect OS
UNAME_S := $(shell uname -s)

# Compiler
CXX = g++

# Base compiler flags
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

# Debug flags (use: make DEBUG=1)
ifdef DEBUG
    CXXFLAGS += -g -DDEBUG
else
    CXXFLAGS += -DNDEBUG
endif

# Platform-specific settings
ifeq ($(UNAME_S),Darwin)
    # macOS
    CXXFLAGS += -Wno-deprecated-declarations
    LDFLAGS = -framework OpenGL -framework GLUT -framework Cocoa
    INCLUDES = -I/usr/local/include
else
    # Linux
    LDFLAGS = -lGL -lGLU -lglut -lm
    INCLUDES = -I/usr/include
endif

# Directories
SRCDIR = Source
OBJDIR = obj
BINDIR = bin

# Target executable
TARGET = $(BINDIR)/marble_game

# Source files (exclude main_v1.cpp - that's the original demo file)
SOURCES = $(filter-out $(SRCDIR)/main_v1.cpp, $(wildcard $(SRCDIR)/*.cpp))

# Object files
OBJECTS = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SOURCES))

# Header files (for dependency tracking)
HEADERS = $(wildcard $(SRCDIR)/*.h)

# Default target
all: directories $(TARGET)

# Create directories
directories:
	@mkdir -p $(OBJDIR)
	@mkdir -p $(BINDIR)

# Link
$(TARGET): $(OBJECTS)
	@echo "Linking $(TARGET)..."
	$(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Build complete!"
	@echo "Run with: ./$(TARGET)"

# Compile
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp $(HEADERS)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean
clean:
	@echo "Cleaning..."
	rm -rf $(OBJDIR) $(BINDIR)
	@echo "Clean complete."

# Rebuild
rebuild: clean all

# Run
run: all
	./$(TARGET)

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: all

# Release build with max optimization
release: CXXFLAGS = -std=c++17 -O3 -DNDEBUG
release: all

# Install dependencies (Linux only)
install-deps:
ifeq ($(UNAME_S),Linux)
	sudo apt-get update
	sudo apt-get install -y freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev build-essential
else
	@echo "On macOS, OpenGL and GLUT are included with Xcode Command Line Tools"
	@echo "Run: xcode-select --install"
endif

# Help
help:
	@echo "Marble Game - Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all         - Build the game (default)"
	@echo "  clean       - Remove build artifacts"
	@echo "  rebuild     - Clean and rebuild"
	@echo "  run         - Build and run the game"
	@echo "  debug       - Build with debug symbols"
	@echo "  release     - Build with maximum optimization"
	@echo "  install-deps - Install dependencies (Linux)"
	@echo "  help        - Show this help message"
	@echo ""
	@echo "Options:"
	@echo "  DEBUG=1     - Enable debug build"
	@echo ""
	@echo "Examples:"
	@echo "  make              - Build the game"
	@echo "  make run          - Build and run"
	@echo "  make DEBUG=1      - Debug build"
	@echo "  make clean all    - Clean rebuild"

.PHONY: all directories clean rebuild run debug release install-deps help
