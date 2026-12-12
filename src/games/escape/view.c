#include "view_adapter.h"
#include "wire.h"
#include "wire_escape.h"
#include "original/Arena/arena.h"
#include "original/Arena/combate.h"
#include "original/Arena/villanoArena.h"
#include "original/Escenarios/camaraJugador.h"
#include "original/Escenarios/cinematicas.h"
#include "original/Escenarios/laberinto.h"
#include "original/Graficos/graficos.h"
#include "original/Historia/arqueologoHistoria.h"
#include "original/Historia/historia.h"
#include "original/Interfaz/menu.h"
#include <GL/freeglut.h>
#include <GL/glu.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALTURA 3.0f
static VIEW view;
static EscapePhase fase;
static Laberinto laberinto;
static Combate combate;
static Proyectil proyectiles[ESCAPE_PROJECTILES];
static Cinematica cine;
static PantallaMenu menu = MENU_PRINCIPAL;
static int anchoVentana = 1000, altoVentana = 720;
static int rostroCargado, diamanteObtenido, arqueologoCamina;
static float tiempo, angulo, rotacionArqueologo, tiempoPaso;
static float sectionSeconds, levelSeconds, victoryTime;
static bool paused, terceraPersona = true, showMap = true, timeout;
static bool keys[256], special[256], inputFailed, graphicsLive;
static unsigned frames;
static uint64_t renderedSeq = UINT64_MAX;
static int question, receivedQuestion, notice, mapLevel = -1;
static char puzzleTitle[ESCAPE_TEXT], puzzleText[ESCAPE_TEXT], answers[ESCAPE_ANSWERS][ESCAPE_TEXT];
static GLuint texturaLadrillo, texturaPiso, texturaPuerta;

static int acertijoResuelto(int type)
{
    return (laberinto.puertasResueltas & (1u << (type - PREGUNTA))) != 0;
}

static int solvedCount(void)
{
    int solved = 0;
    for (int type = PREGUNTA; type <= ALTAR; type++) solved += acertijoResuelto(type);
    return solved;
}

static int salidaAbierta(void) { return solvedCount() == laberinto.totalAcertijos; }

#include "labyrinth_draw.inc"
#include "arena_draw.inc"

static void overlayStart(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, anchoVentana, 0, altoVentana);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

static void overlayEnd(void)
{
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

static float puzzleY(void) { return altoVentana * .5f - 116; }

static void mazeOverlay(void)
{
    char text[100];
    overlayStart();
    glColor3f(.08f, .06f, .04f);
    rectangulo(0, altoVentana - 88, anchoVentana, 88);
    rectangulo(0, 0, anchoVentana, 56);
    glColor3f(1, .86f, .61f);
    snprintf(text, sizeof(text), "Nivel %d   |   Acertijos %d/%d   |   Tiempo %d s", laberinto.nivel,
             solvedCount(), laberinto.totalAcertijos, (int)ceilf(fmaxf(0, sectionSeconds)));
    texto(16, altoVentana - 26, text);
    if (laberinto.nivel == 1) {
        snprintf(text, sizeof(text), "Tiempo total %d s", (int)ceilf(fmaxf(0, levelSeconds)));
        texto(16, altoVentana - 53, text);
    }
    if (showMap && anchoVentana > 350 && altoVentana > 240) dibujarMapa();
    static const char *const notices[] = {"", "Acercate a las puertas doradas para abrir los acertijos.",
        "Puerta abierta. Sigue avanzando.", "Reliquia guardada.", "El altar requiere tres reliquias.",
        "Respuesta incorrecta. Pierdes 15 segundos.", "Corre. La criatura esta cerca."};
    glColor3f(1, .86f, .61f);
    if (salidaAbierta()) texto(16, 34, "Recoge el diamante de la salida azul con E.");
    else if (notice > 0 && notice < (int)(sizeof(notices) / sizeof(notices[0]))) texto(16, 34, notices[notice]);
    glColor3f(1, 1, 1);
    texto(16, 11, "WASD  Mover | Flechas  Girar | E  Usar | C  Camara | M  Mapa | P  Pausa | L  Niveles");
    if (paused || question) {
        const float y = puzzleY();
        glColor3f(.13f, .09f, .06f);
        rectangulo(28, y, anchoVentana - 56, 232);
        glColor3f(1, .86f, .61f);
        if (paused) {
            texto(48, y + 174, "Pausa");
            texto(48, y + 134, "P para continuar | R para reiniciar | L para volver a niveles");
        } else if (question == receivedQuestion) {
            texto(48, y + 196, puzzleTitle);
            texto(48, y + 162, puzzleText);
            for (int i = 0; i < ESCAPE_ANSWERS; i++) {
                glColor3f(.27f, .18f, .12f);
                rectangulo(46, y + 120 - 29 * i, anchoVentana - 92, 25);
                glColor3f(1, .86f, .61f);
                texto(53, y + 126 - 29 * i, answers[i]);
            }
            texto(48, y + 20, "1, 2, 3 para responder | E para cerrar");
        }
    }
    overlayEnd();
}

static void drawMaze(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(70, (float)anchoVentana / altoVentana, .08, 100);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if (terceraPersona) {
        const CamaraJugador cam = calcularCamaraJugador(&laberinto, angulo, salidaAbierta());
        gluLookAt(cam.x, cam.y, cam.z, cam.objetivoX, cam.objetivoY, cam.objetivoZ, 0, 1, 0);
    } else {
        const float rad = angulo * PI / 180;
        gluLookAt(laberinto.jugadorX, 1.6f, laberinto.jugadorZ,
                  laberinto.jugadorX + sinf(rad), 1.6f, laberinto.jugadorZ + cosf(rad), 0, 1, 0);
    }
    lucesGC(LUZ_LABERINTO, laberinto.jugadorX, 2.3f, laberinto.jugadorZ);
    dibujarLaberinto();
    dibujarVillano();
    if (terceraPersona) dibujarJugador();
    mazeOverlay();
}

static void drawCombat(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(65, (double)anchoVentana / altoVentana, .1, 100);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const float rad = combate.angulo * PI / 180;
    gluLookAt(combate.jugadorX, ALTURA_OJOS, combate.jugadorZ,
              combate.jugadorX + sinf(rad), ALTURA_OJOS, combate.jugadorZ - cosf(rad), 0, 1, 0);
    const float dx = combate.jugadorX - combate.villanoX, dz = combate.jugadorZ - combate.villanoZ;
    const float distance = fmaxf(.1f, hypotf(dx, dz));
    lucesGC(LUZ_ARENA, combate.villanoX + 2.5f * dx / distance,
            combate.villanoY + 1, combate.villanoZ + 2.5f * dz / distance);
    dibujarArena();
    dibujarVillanoCombate();
    dibujarProyectiles();
    overlayStart();
    char text[64];
    float width = anchoVentana * .32f;
    glColor3f(1, 1, 1);
    snprintf(text, sizeof(text), "Arqueologo  %d / 100", combate.vidaJugador);
    texto(20, altoVentana - 25, text);
    snprintf(text, sizeof(text), "Villano  %d / 100", combate.vidaVillano);
    texto(anchoVentana - width - 20, altoVentana - 25, text);
    barraVida(20, altoVentana - 50, width, combate.vidaJugador, .25f, .75f, .35f);
    barraVida(anchoVentana - width - 20, altoVentana - 50, width, combate.vidaVillano, .85f, .23f, .18f);
    glColor3f(1, 1, 1);
    texto(20, 17, "WASD  Mover | Flechas  Girar | Espacio o clic  Disparar | P  Pausa | L  Niveles");
    const float x = anchoVentana * .5f, y = altoVentana * .5f;
    if (paused) {
        glColor3f(.12f, .09f, .06f);
        rectangulo(x - 135, y - 42, 270, 84);
        glColor3f(1, .86f, .61f);
        texto(x - 105, y + 7, "Pausa | P para continuar");
    } else {
        glBegin(GL_LINES);
        glVertex2f(x - 8, y); glVertex2f(x + 8, y);
        glVertex2f(x, y - 8); glVertex2f(x, y + 8);
        glEnd();
    }
    overlayEnd();
}

static void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (cine.tipo != SIN_CINEMATICA) {
        dibujarCinematica(&cine, anchoVentana, altoVentana, texturaLadrillo, rostroCargado);
        if (paused) dibujarPausaCine(anchoVentana, altoVentana);
        if (fase < ESCAPE_WON) dibujarControlesCine(anchoVentana, altoVentana, paused);
    } else if (fase == ESCAPE_MAZE) drawMaze();
    else if (fase == ESCAPE_ARENA) drawCombat();
    else if (fase == ESCAPE_WON) dibujarVictoria(victoryTime, anchoVentana, altoVentana);
    else if (fase == ESCAPE_LOST) dibujarGameOver(anchoVentana, altoVentana, timeout);
    else dibujarMenu(menu, anchoVentana, altoVentana, NULL);
    glutSwapBuffers();
}

static void applyWorld(void)
{
    YAH_DICT *state = yahDictGetDict(view.world, yahHashString("match"));
    if (!state) return;
    const EscapePhase previous = fase;
    fase = number(state, "phase");
    if (previous != ESCAPE_MENU && fase == ESCAPE_MENU) menu = MENU_NIVELES;
    paused = number(state, "paused") != 0;
    question = number(state, "question");
    notice = number(state, "notice");
    timeout = number(state, "timeout") != 0;
    diamanteObtenido = number(state, "diamond");
    const int level = number(state, "level");
    if (level != mapLevel) { mapLevel = level; showMap = true; }
    cargarMapa(&laberinto, level);
    laberinto.puertasResueltas = (unsigned)number(state, "doors");
    const int relics = number(state, "relics");
    int index = 0;
    for (int r = 0; r < laberinto.filas; r++) {
        for (int c = 0; c < laberinto.columnas; c++) {
            if (laberinto.mapa[r][c] == RELIQUIA && (relics & (1 << index++))) laberinto.mapa[r][c] = PASILLO;
        }
    }
    const float *clocks = vector(state, "clocks");
    if (clocks) {
        sectionSeconds = clocks[0];
        levelSeconds = clocks[1];
        iniciarCinematica(&cine, (tipoCinematica)number(state, "film"));
        (void)actualizarCinematica(&cine, clocks[2]);
        victoryTime = clocks[3];
    }
    const float *person = vector(state, "maze_player"), *other = vector(state, "maze_other");
    if (person && other) {
        laberinto.jugadorX = person[0]; laberinto.jugadorZ = person[1];
        laberinto.villanoX = other[0]; laberinto.villanoZ = other[1];
        angulo = person[2]; arqueologoCamina = person[3] != 0;
        rotacionArqueologo = other[2]; tiempoPaso = other[3];
    }
    if (fase != ESCAPE_ARENA) return;
    person = vector(state, "arena_player");
    other = vector(state, "arena_other");
    const float *arenaClock = vector(state, "arena_clock");
    if (!person || !other || !arenaClock) return;
    combate = (Combate){.jugadorX = person[0], .jugadorZ = person[1], .angulo = person[2], .vidaJugador = (int)person[3],
        .villanoX = other[0], .villanoY = other[1], .villanoZ = other[2], .vidaVillano = (int)other[3],
        .tiempo = arenaClock[0], .tiempoAtaque = arenaClock[1]};
    int count = 0;
    const YAH_VALUE *list = yahDictGetArray(state, yahHashString("projectiles"), &count);
    for (int i = 0; list && i < count && i < ESCAPE_PROJECTILES; i++) {
        if (list[i].type != YAH_TYPE_VEC4) continue;
        const float *p = list[i].data.vec;
        proyectiles[i] = (Proyectil){.x = p[0], .y = p[1], .z = p[2], .enemigo = (int)p[3], .siguiente = combate.proyectiles};
        combate.proyectiles = &proyectiles[i];
    }
}

static bool copyText(const cJSON *item, char text[ESCAPE_TEXT])
{
    if (!cJSON_IsString(item)) return false;
    snprintf(text, ESCAPE_TEXT, "%s", item->valuestring);
    return true;
}

static void viewEvent(const char *type, const cJSON *payload, void *user)
{
    (void)user;
    if (strcmp(type, "game_event")) return;
    const cJSON *name = cJSON_GetObjectItemCaseSensitive(payload, "name");
    if (!cJSON_IsString(name) || strcmp(name->valuestring, "puzzle_opened")) return;
    const cJSON *data = cJSON_GetObjectItemCaseSensitive(payload, "data");
    const cJSON *token = cJSON_GetObjectItemCaseSensitive(data, "question");
    if (!cJSON_IsNumber(token) || token->valueint <= receivedQuestion) return;
    if (!copyText(cJSON_GetObjectItemCaseSensitive(data, "title"), puzzleTitle) ||
        !copyText(cJSON_GetObjectItemCaseSensitive(data, "text"), puzzleText)) return;
    const cJSON *options = cJSON_GetObjectItemCaseSensitive(data, "answers");
    for (int i = 0; i < ESCAPE_ANSWERS; i++) if (!copyText(cJSON_GetArrayItem(options, i), answers[i])) return;
    receivedQuestion = token->valueint;
}

static void sendEvent(const char *action, int value)
{
    cJSON *controls = cJSON_CreateObject();
    bool ok = controls && cJSON_AddStringToObject(controls, "action", action);
    if (!strcmp(action, "answer")) {
        if (!question || question != receivedQuestion) { cJSON_Delete(controls); return; }
        ok = ok && cJSON_AddNumberToObject(controls, "option", value) &&
                   cJSON_AddNumberToObject(controls, "question", question);
    } else if (!strcmp(action, "level")) {
        ok = ok && cJSON_AddNumberToObject(controls, "level", value);
    }
    if (!ok || !viewInput(&view, true, controls)) inputFailed = true;
    cJSON_Delete(controls);
}

static void act(AccionMenu action)
{
    switch (action) {
        case ACCION_JUGAR: menu = MENU_NIVELES; break;
        case ACCION_CONTROLES: menu = MENU_CONTROLES; break;
        case ACCION_VOLVER: menu = MENU_PRINCIPAL; break;
        case ACCION_HISTORIA: sendEvent("history", 0); break;
        case ACCION_NIVEL0: sendEvent("level", 0); break;
        case ACCION_NIVEL1: sendEvent("level", 1); break;
        case ACCION_REPRODUCIR: case ACCION_PAUSAR: sendEvent("pause", 0); break;
        case ACCION_REINICIAR: sendEvent("restart", 0); break;
        case ACCION_SALIR_CINE: sendEvent("back", 0); break;
        case ACCION_SALIR: glutLeaveMainLoop(); break;
        case ACCION_NINGUNA: break;
    }
}

static void down(unsigned char raw, int x, int y)
{
    (void)x;
    (void)y;
    const unsigned char key = (unsigned char)tolower(raw);
    if (key == 27) { glutLeaveMainLoop(); return; }
    if (cine.tipo == SIN_CINEMATICA && fase == ESCAPE_MENU) { act(teclaMenu(menu, key)); return; }
    if (key == 'p') sendEvent("pause", 0);
    else if (key == 'r') sendEvent("restart", 0);
    else if (key == 'l') sendEvent("back", 0);
    else if (key == 'c' && fase == ESCAPE_MAZE) terceraPersona = !terceraPersona;
    else if (key == 'm' && fase == ESCAPE_MAZE) showMap = !showMap;
    else if (key == 'e') sendEvent("interact", 0);
    else if (key == 'v') sendEvent("reverse", 0);
    else if (key >= '1' && key <= '3') sendEvent("answer", key - '0');
    else keys[key] = true;
}

static void up(unsigned char key, int x, int y) { (void)x; (void)y; keys[tolower(key)] = false; }
static void specialDown(int key, int x, int y)
{
    (void)x;
    (void)y;
    if (fase == ESCAPE_MENU && cine.tipo == SIN_CINEMATICA && (key == GLUT_KEY_F1 || key == GLUT_KEY_F2)) {
        sendEvent("level", key == GLUT_KEY_F2);
    } else if (key >= 0 && key < 256) special[key] = true;
}

static void specialUp(int key, int x, int y)
{
    (void)x;
    (void)y;
    if (key >= 0 && key < 256) special[key] = false;
}

static void mouse(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    if (cine.tipo != SIN_CINEMATICA) {
        if (fase < ESCAPE_WON) act(clicMenu(MENU_CINEMATICA, anchoVentana, altoVentana, paused, x, y));
    } else if (fase == ESCAPE_MENU) act(clicMenu(menu, anchoVentana, altoVentana, 0, x, y));
    else if (fase == ESCAPE_ARENA) sendEvent("shoot", 0);
    else if (question && !paused && x >= 46 && x <= anchoVentana - 46) {
        const float height = altoVentana - y;
        for (int i = 0; i < ESCAPE_ANSWERS; i++) {
            const float bottom = puzzleY() + 120 - 29 * i;
            if (height >= bottom && height <= bottom + 25) sendEvent("answer", i + 1);
        }
    }
}

static void timer(int unused)
{
    (void)unused;
    if (inputFailed || !viewPoll(&view, viewEvent, NULL)) {
        if (inputFailed) view.failed = true;
        glutLeaveMainLoop();
        return;
    }
    if (renderedSeq != view.seq) {
        renderedSeq = view.seq;
        applyWorld();
        tiempo = (float)view.tick / 60;
    }
    if (frames++ % 3 == 0) {
        cJSON *controls = cJSON_CreateObject();
        const float forward = (keys['w'] || special[GLUT_KEY_UP]) - (keys['s'] || special[GLUT_KEY_DOWN]);
        const bool ok = controls && cJSON_AddNumberToObject(controls, "forward", forward) &&
            cJSON_AddNumberToObject(controls, "lateral", keys['d'] - keys['a']) &&
            cJSON_AddNumberToObject(controls, "turn", special[GLUT_KEY_LEFT] - special[GLUT_KEY_RIGHT]) &&
            cJSON_AddNumberToObject(controls, "fire", keys[' ']) && viewInput(&view, false, controls);
        cJSON_Delete(controls);
        if (!ok) inputFailed = true;
    }
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

static void reshape(int w, int h)
{
    anchoVentana = w > 0 ? w : 1;
    altoVentana = h > 0 ? h : 1;
    glViewport(0, 0, anchoVentana, altoVentana);
}

static void cleanup(void)
{
    if (!graphicsLive) return;
    graphicsLive = false;
    const GLuint textures[] = {texturaLadrillo, texturaPiso, texturaPuerta};
    glDeleteTextures(3, textures);
    liberarTexturasArena();
    liberarVillanoArena();
    liberarHistoria();
}

int main(int argc, char **argv)
{
    if (!viewOpen(&view)) { fputs("Invalid init_view\n", stderr); _Exit(1); }
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(anchoVentana, altoVentana);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    const int window = glutCreateWindow("Escape the Maw");
    glClearColor(.08f, .06f, .04f, 1);
    iniciarGraficosGC(LUZ_LABERINTO);
    texturaLadrillo = cargarTexturaGC(TEX_MURO);
    texturaPiso = cargarTexturaGC(TEX_PISO);
    texturaPuerta = cargarTexturaGC(TEX_MADERA);
    cargarTexturasArena();
    rostroCargado = iniciarVillanoArena();
    const bool history = iniciarHistoria();
    graphicsLive = true;
    if (!rostroCargado || !history || !viewReady(&view)) {
        fputs("Could not initialize Escape the Maw assets or view\n", stderr);
        cleanup();
        glutDestroyWindow(window);
        viewClose(&view);
        _Exit(2);
    }
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(down);
    glutKeyboardUpFunc(up);
    glutMouseFunc(mouse);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutCloseFunc(cleanup);
    glutIgnoreKeyRepeat(1);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    _Exit(viewClose(&view) ? 0 : 3);
}
