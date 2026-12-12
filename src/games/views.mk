# Included alongside the SDK's Makefile.view from src/sdk/c.
GAMES := ../../games
ORIGINAL := $(GAMES)/escape/original
BOARD := $(GAMES)/common/board_view.c $(GAMES)/common/board_view.h
WIRE := $(GAMES)/common/wire.h
ESCAPE := $(GAMES)/escape/view.c $(addprefix $(ORIGINAL)/,\
    Arena/arena.c Arena/geometria.c Arena/villanoArena.c \
    Escenarios/camaraJugador.c Escenarios/cinematicas.c Escenarios/mapa.c Escenarios/relojCinematica.c \
    Estructuras/colaCinematicas.c Graficos/graficos.c Graficos/texturas.c \
    Historia/arqueologoHistoria.c Historia/caraHumana.c Historia/historia.c \
    Interfaz/menu.c Interfaz/menuDibujo.c Personajes/Villano/Grafo.c Personajes/Villano/Rostro.c Personajes/Villano/Textura.c)
ESCAPE_HEADERS := $(wildcard $(GAMES)/escape/*.h $(GAMES)/escape/*.inc $(ORIGINAL)/*/*.h $(ORIGINAL)/Personajes/Villano/*.h)

$(GAMES)/build/%-view$(EXE): $(GAMES)/%/view.c $(BOARD) $(WIRE) $(VIEW_SDK) $(VIEW_HEADERS) $(wildcard $(GAMES)/*/rules.h)
	$(CC) $(CPPFLAGS) -I$(GAMES)/common $(CFLAGS) $< $(filter %.c,$(BOARD)) $(VIEW_SDK) $(LDFLAGS) $(LDLIBS) $(GL_LIBS) -o $@

$(GAMES)/build/escape-view$(EXE): $(ESCAPE) $(ESCAPE_HEADERS) $(WIRE) $(VIEW_SDK) $(VIEW_HEADERS)
	$(CC) $(CPPFLAGS) -I$(GAMES)/common -I$(ORIGINAL)/Personajes/Villano $(CFLAGS) $(ESCAPE) $(VIEW_SDK) $(LDFLAGS) $(LDLIBS) $(GL_LIBS) -o $@
