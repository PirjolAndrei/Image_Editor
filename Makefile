CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic

TARGET := image_editor
SOURCES := main.cpp image.cpp image_operations.cpp
HEADERS := color.h point.h selection.h image.h image_operations.h helper_functions.h

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

clean:
	rm -f $(TARGET)
