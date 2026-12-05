CXX ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic

CORE := src/expression.cpp src/heap.cpp src/session.cpp
HEADERS := $(wildcard src/*.h)
GUI := $(wildcard src/gui/*.cpp)

RAYLIB_FLAGS ?= $(shell pkg-config --cflags --libs raylib 2>/dev/null || \
	echo "-I$$(brew --prefix raylib)/include -L$$(brew --prefix raylib)/lib -lraylib")

ifeq ($(shell uname),Darwin)
GUI += src/gui/clicks_mac.mm
GUI_FLAGS := -framework AppKit
endif

tabflow: $(CORE) src/main.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) src/main.cpp $(LDFLAGS) -o $@

tabflow-gui: $(CORE) $(GUI) $(HEADERS) $(wildcard src/gui/*.h)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) $(GUI) $(LDFLAGS) $(RAYLIB_FLAGS) $(GUI_FLAGS) -o $@

gui: tabflow-gui
	./tabflow-gui

demo: tabflow-gui
	./tabflow-gui --demo

clean:
	rm -f tabflow tabflow-gui

.PHONY: gui demo clean
