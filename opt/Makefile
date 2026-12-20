CXX = g++

SRC = $(wildcard src/*.cpp)
OBJECTS = $(patsubst src/%.cpp,build/%.o,$(SRC))
DEBUG_OBJECTS = $(patsubst src/%.cpp,build/debug/%.o,$(SRC))

CXX_FLAGS = -O3 -march=native -Wall -Wextra -I./include
DEBUG_FLAGS = -O0 -g3 -Wall -Wextra -I./include
GTK_FLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS = $(shell pkg-config --libs gtk+-3.0)

TARGET = build/app
DEBUG_TARGET = build/debug/app

DEP = $(OBJECTS:.o=.d) $(DEBUG_OBJECTS:.o=.d)


all: $(TARGET)

app: $(TARGET)

debug: $(DEBUG_TARGET)

cli: $(TARGET)

gtk: $(TARGET)


build/%.o: src/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CXX_FLAGS) -MMD -MP -c $< -o $@


build/gtk_ex.o: src/gtk_ex.cpp
	mkdir -p $(@D)
	$(CXX) $(CXX_FLAGS) $(GTK_FLAGS) -MMD -MP -c $< -o $@


build/gui_params.o: src/gui_params.cpp
	mkdir -p $(@D)
	$(CXX) $(CXX_FLAGS) $(GTK_FLAGS) -MMD -MP -c $< -o $@


$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) $(GTK_LIBS) -o $@


build/debug/%.o: src/%.cpp
	mkdir -p $(@D)
	$(CXX) $(DEBUG_FLAGS) -MMD -MP -c $< -o $@


build/debug/gtk_ex.o: src/gtk_ex.cpp
	mkdir -p $(@D)
	$(CXX) $(DEBUG_FLAGS) $(GTK_FLAGS) -MMD -MP -c $< -o $@


build/debug/gui_params.o: src/gui_params.cpp
	mkdir -p $(@D)
	$(CXX) $(DEBUG_FLAGS) $(GTK_FLAGS) -MMD -MP -c $< -o $@


$(DEBUG_TARGET): $(DEBUG_OBJECTS)
	$(CXX) $(DEBUG_OBJECTS) $(GTK_LIBS) -o $@


clean:
	rm -rf build


.PHONY: all app debug cli gtk clean

-include $(DEP)
