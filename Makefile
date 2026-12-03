CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc
LDFLAGS  := -lncursesw -lmpv -ldl

TARGET   := player
TAG_TOOL := tsound-tag
SRC_DIR  := src
TOOL_DIR := tools
OBJ_DIR  := build
BIN_DIR  := /usr/local/bin

SRCS     := $(wildcard $(SRC_DIR)/*.cpp)
OBJS     := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
DEPS     := $(OBJS:.o=.d)

.PHONY: all clean install uninstall run

all: $(TARGET) $(TAG_TOOL)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

$(TAG_TOOL): $(TOOL_DIR)/tsound_tag.cpp
	$(CXX) -std=c++17 -O2 -Wall -Wextra $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: $(TARGET)
	./$(TARGET)

install: all
	install -Dm755 $(TARGET) $(BIN_DIR)/tsound
	install -Dm755 $(TAG_TOOL) $(BIN_DIR)/$(TAG_TOOL)

uninstall:
	rm -f $(BIN_DIR)/tsound $(BIN_DIR)/$(TAG_TOOL)

clean:
	rm -rf $(OBJ_DIR) $(TARGET) $(TAG_TOOL)

-include $(DEPS)
