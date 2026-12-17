SRC = src/main.cpp \
      src/loading.cpp \
      src/vkdr_2.cpp \
      src/map.cpp \
      src/imgui/imgui.cpp \
      src/imgui/imgui_draw.cpp \
      src/imgui/imgui_tables.cpp \
      src/imgui/imgui_widgets.cpp \
      src/imgui/backends/imgui_impl_sdl2.cpp \
      src/imgui/backends/imgui_impl_opengl3.cpp

# Automaticky vygeneruje seznam .o souborů ze seznamu .cpp
OBJ = $(SRC:.cpp=.o)
DEP = $(OBJ:.o=.d)

ifeq ($(OS),Windows_NT)
    CXX = g++
    SDL_PATH = SDL2_windows
    OUT = program_win64.exe
    CXXFLAGS = -std=c++20 -I$(SDL_PATH)/include -I$(SDL_PATH)/include/SDL2 -Isrc/imgui -Isrc/imgui/backends -O2 -march=native -DNDEBUG -w
    LDFLAGS = -static -L$(SDL_PATH)/lib -lglew32 -lmingw32 -lSDL2main -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lopengl32 -lcomdlg32 -lole32 -luuid -lgdi32 -limm32 -lwinmm -lversion -lcfgmgr32 -lsetupapi -lrpcrt4 -loleaut32 -lm
    RM = rm -f
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        CXX = clang++
        OUT = program
        CXXFLAGS = -std=c++20 -Flibs \
                   -Ilibs/SDL2.framework/Headers \
                   -Ilibs/SDL2_ttf.framework/Headers \
                   -Ilibs/SDL2_image.framework/Headers \
                   -Ilibs/SDL2_mixer.framework/Headers \
                   -Isrc/imgui -Isrc/imgui/backends \
                   -O2 -DNDEBUG -w
        LDFLAGS = -Flibs -framework SDL2 -framework SDL2_image -framework SDL2_ttf -framework SDL2_mixer -Wl,-rpath,@executable_path/libs -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -lm
        RM = rm -f
    else
        CXX = g++
        OUT = program_rpi
        CXXFLAGS = -std=c++2a -I/usr/include/SDL2 -Isrc/imgui -Isrc/imgui/backends -O2 -march=native -DNDEBUG -w
        LDFLAGS = -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lGL -lGLEW -lm
        RM = rm -f
    endif
endif

.PHONY: all clean

all: $(OUT)

$(OUT): $(OBJ)
	$(CXX) $(OBJ) -o $(OUT) $(LDFLAGS)

# Přidáno -MMD -MP pro automatické sledování .hpp souborů
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

# Načtení vygenerovaných závislostí na hlavičkových souborech
-include $(DEP)

clean:
	$(RM) $(OUT) $(OBJ) $(DEP)