SDK := ../sdk/c
GAMES := pong snake maze escape
PYTHON ?= python3
CJSON_CFLAGS ?= $(shell pkg-config --cflags libcjson 2>/dev/null)
SDK_HEADERS := $(patsubst $(SDK)/%,%,$(wildcard $(SDK)/include/*.h $(SDK)/../../engine/YAHAIRA/src/*.h $(SDK)/../../engine/YAHAIRA/src/api/*/*.h))
PACKAGES ?= ../../packages
ifeq ($(OS),Windows_NT)
EXE := .exe
endif

.PHONY: all servers views package check check-view clean $(GAMES) $(addsuffix -server,$(GAMES)) $(addsuffix -view,$(GAMES))
all: servers views
servers: $(addsuffix -server,$(GAMES))
views: $(addsuffix -view,$(GAMES))

COMMON_SERVER := common/results.c
DEMO_SERVER := $(COMMON_SERVER) common/match.c
ORIGINAL := escape/original
ESCAPE_SERVER := $(COMMON_SERVER) escape/server.c $(addprefix $(ORIGINAL)/,\
    Arena/combate.c Arena/geometria.c Escenarios/acertijos.c Escenarios/bancoAcertijos.c \
    Escenarios/laberinto.c Escenarios/mapa.c Escenarios/relojCinematica.c \
    Estructuras/colaCinematicas.c Motor/motorJuego.c)

build:
	mkdir -p build

$(addsuffix -server,$(GAMES)): %-server: | build
	$(MAKE) -C $(SDK) SDK_EXE=../../games/build/$@$(EXE) \
	    GAME="$(addprefix ../../games/,$(if $(filter escape,$*),$(ESCAPE_SERVER),$(DEMO_SERVER) $*/server.c))" \
	    CJSON_CFLAGS="$(CJSON_CFLAGS) -I../../games/common" \
	    HEADERS="$(addprefix ../../games/,$(wildcard common/*.h $*/*.h $*/original/*/*.h)) $(SDK_HEADERS)"

$(addsuffix -view,$(GAMES)): %-view: | build
	$(MAKE) -C $(SDK) -f Makefile.view -f ../../games/views.mk ../../games/build/$@$(EXE)

$(GAMES): %: %-server %-view

package: all
	$(PYTHON) stage.py --packages "$(PACKAGES)"

check: servers
	$(PYTHON) test_games.py

check-view: package
	$(PYTHON) test_games.py --views "$(PACKAGES)"

clean:
	rm -rf build
