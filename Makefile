CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -I src
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
TARGET = $(BUILD_DIR)/rmc7

SOURCES = src/lexer/Lexer.cc \
          src/lexer/Preprocessor.cc \
          src/parser/Parser.cc \
          src/parser/Helper.cc \
          src/parser/ASTNode.cc \
          src/parser/DeclarationNode.cc \
          src/parser/DeclarationNodePrint.cc \
          src/parser/ExpressionNode.cc \
          src/parser/ExpressionNodePrint.cc \
          src/parser/StatementNode.cc \
          src/parser/StatementNodePrint.cc \
          src/OutputWriter.cc \
          src/Main.cc
OBJECTS = $(patsubst src/%.cc,$(OBJ_DIR)/%.o,$(SOURCES))

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(dir $@)
	@echo "[LD] $(TARGET)"
	@$(CXX) $(CXXFLAGS) $(OBJECTS) -o $(TARGET)

$(OBJ_DIR)/%.o: src/%.cc
	@mkdir -p $(dir $@)
	@echo "[CC] $<"
	@$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@echo "[CLEAN]"
	@rm -rf $(BUILD_DIR)

run: all
	@echo "[RUN] $(TARGET)"
	@./$(TARGET)

.PHONY: all clean run
