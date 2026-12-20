CXX = g++

SRC = $(filter-out src/main.cpp src/gtk_ex.cpp src/gui_params.cpp,$(wildcard src/*.cpp))
COMMON_OBJECTS = $(patsubst src/%.cpp,build/%.o,$(SRC))

CXX_FLAGS = -O3 -march=native -Wall -Wextra -I./include
DEBUG_FLAGS = -O0 -g3 -Wall -Wextra -I./include

CLI_TARGET = build/cli
CLI_OBJECTS = build/main.o $(COMMON_OBJECTS) 
CLI_DEP = $(CLI_OBJECTS:.o=.d)

GTK_TARGET = build/gtk
GTK_OBJECTS = build/gtk_ex.o build/gui_params.o $(COMMON_OBJECTS) 
GTK_DEP = $(GTK_OBJECTS:.o=.d)
GTK_FLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS = $(shell pkg-config --libs gtk+-3.0)


DEBUG_TARGET = build/debug/cli
DEBUG_OBJECTS = build/debug/main.o $(patsubst src/%.cpp,build/debug/%.o,$(SRC))
DEBUG_DEP = $(DEBUG_OBJECTS:.o=.d)


cli: $(CLI_TARGET)

gtk: $(GTK_TARGET)

debug: $(DEBUG_TARGET)


build/%.o: src/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CXX_FLAGS) -MMD -MP -c $< -o $@


$(CLI_TARGET): $(CLI_OBJECTS)
	$(CXX) $(CLI_OBJECTS) -o $@


$(GTK_TARGET): $(GTK_OBJECTS)
	$(CXX) $(GTK_OBJECTS) $(GTK_LIBS) -o $@

build/gtk_ex.o: src/gtk_ex.cpp
	mkdir -p $(@D)
	$(CXX) $(CXX_FLAGS) $(GTK_FLAGS) -MMD -MP -c $< -o $@


build/gui_params.o: src/gui_params.cpp
	mkdir -p $(@D)
	$(CXX) $(CXX_FLAGS) $(GTK_FLAGS) -MMD -MP -c $< -o $@


$(DEBUG_TARGET): $(DEBUG_OBJECTS)
	$(CXX) $(DEBUG_OBJECTS) -o $@

build/debug/%.o: src/%.cpp
	mkdir -p $(@D)
	$(CXX) $(DEBUG_FLAGS) -MMD -MP -c $< -o $@


clean:
	rm -rf build


.PHONY: all debug clean

-include $(CLI_DEP) $(GTK_DEP) $(DEBUG_DEP)

