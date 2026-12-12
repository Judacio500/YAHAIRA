#include "match.h"
#include "wire_escape.h"
#include "original/Arena/combate.h"
#include "original/Escenarios/acertijos.h"
#include "original/Escenarios/cinematicas.h"
#include "original/Escenarios/laberinto.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TRAVEL_SECONDS = 60, PUZZLE_SECONDS = 30, LEVEL_SECONDS = 300, PENALTY = 15 };
static Player player;
static EscapePhase escapePhase;
static Laberinto maze;
static Combate arena;
static Cinematica film;
static ColaCinematicas credits;
static bool paused, preview, walking, armed, solvedExit, timeout;
static bool visited[4];
static int forward, lateral, turn, fire;
static int question, nextQuestion, sentQuestion, relicMask;
static int notice;
static float angle, stepAngle, stepTime, clockLevel, clockSection, checkClock, noticeClock, resultTime;
static uint64_t resultTick;

static void stopMoving(void)
{
    forward = lateral = turn = fire = 0;
    walking = false;
}

static void note(int message)
{
    notice = message;
    noticeClock = 4;
}

static void resetLevel(int level)
{
    cerrarMotorArena();
    liberarProyectiles(&arena);
    cargarNivel(&maze, level);
    iniciarAcertijos(level);
    iniciarCinematica(&film, SIN_CINEMATICA);
    escapePhase = ESCAPE_MAZE;
    memset(visited, 0, sizeof(visited));
    angle = stepAngle = 90;
    stepTime = checkClock = 0;
    clockSection = TRAVEL_SECONDS;
    clockLevel = LEVEL_SECONDS;
    paused = preview = solvedExit = timeout = false;
    armed = true;
    question = relicMask = 0;
    stopMoving();
    note(1);
}

static bool exitOpen(void) { return totalResueltos() == maze.totalAcertijos; }

static void closePuzzle(void)
{
    cerrarAcertijo();
    question = 0;
}

static void enterArena(void)
{
    cerrarMotorLaberinto();
    iniciarCinematica(&film, SIN_CINEMATICA);
    iniciarCombate(&arena);
    stopMoving();
    paused = false;
    escapePhase = ESCAPE_ARENA;
}

static void exitFilm(void)
{
    if (film.tipo == CINE_SALIDA && !preview) {
        enterArena();
    } else if (film.tipo == CINE_ALERTA) {
        if (question) clockSection = fminf(clockSection, 10);
        note(6);
    }
    iniciarCinematica(&film, SIN_CINEMATICA);
    paused = preview = false;
}

static void defeat(bool byTime)
{
    escapePhase = ESCAPE_LOST;
    timeout = byTime;
    closePuzzle();
    stopMoving();
    iniciarCinematica(&film, CINE_DERROTA);
}

static int nearTarget(int *targetRow, int *targetCol)
{
    const int row = (int)floorf(maze.jugadorZ / TAM_CELDA);
    const int col = (int)floorf(maze.jugadorX / TAM_CELDA);
    const int offsets[5][2] = {{0,0}, {-1,0}, {1,0}, {0,-1}, {0,1}};
    float nearest = 3.2f;
    int target = PASILLO;
    for (int i = 0; i < 5; i++) {
        const int r = row + offsets[i][0], c = col + offsets[i][1];
        if (r < 0 || c < 0 || r >= maze.filas || c >= maze.columnas) continue;
        const int cell = maze.mapa[r][c];
        if (cell < PREGUNTA || cell > RELIQUIA || acertijoResuelto(cell)) continue;
        const float distance = hypotf(centroCelda(c) - maze.jugadorX, centroCelda(r) - maze.jugadorZ);
        if (distance < nearest) {
            nearest = distance;
            target = cell;
            *targetRow = r;
            *targetCol = c;
        }
    }
    return target;
}

static void openPuzzle(int target, int row, int col)
{
    const int opened = abrirAcertijo(target);
    if (opened == -1) note(4);
    if (opened != 1) return;
    if (!visited[target - PREGUNTA]) {
        visited[target - PREGUNTA] = true;
        clockSection = PUZZLE_SECONDS;
    }
    angle = atan2f(centroCelda(col) - maze.jugadorX, centroCelda(row) - maze.jugadorZ) * 180 / PI;
    question = ++nextQuestion;
    stopMoving();
}

static void interact(void)
{
    if (question) { closePuzzle(); return; }
    if (exitOpen() && celdaActual(&maze, maze.jugadorX, maze.jugadorZ) == SALIDA) {
        solvedExit = true;
        stopMoving();
        iniciarCinematica(&film, CINE_SALIDA);
        return;
    }
    int row = 0, col = 0;
    const int target = nearTarget(&row, &col);
    if (target >= PREGUNTA && target <= ALTAR) {
        openPuzzle(target, row, col);
    } else if (target == RELIQUIA && agregarReliquia()) {
        int index = 0;
        Laberinto original;
        cargarMapa(&original, maze.nivel);
        for (int r = 0; r < original.filas; r++) {
            for (int c = 0; c < original.columnas; c++) {
                if (original.mapa[r][c] != RELIQUIA) continue;
                if (r == row && c == col) relicMask |= 1 << index;
                ++index;
            }
        }
        maze.mapa[row][col] = PASILLO;
        note(3);
    }
}

static void answer(int option)
{
    const int outcome = responderAcertijo(option);
    if (outcome == 1) {
        for (int type = PREGUNTA; type <= ALTAR; type++) {
            if (acertijoResuelto(type)) maze.puertasResueltas |= 1u << (type - PREGUNTA);
        }
        clockSection = TRAVEL_SECONDS;
        closePuzzle();
        note(2);
    } else if (outcome == -1) {
        clockSection -= PENALTY;
        if (maze.nivel == 1) clockLevel -= PENALTY;
        note(5);
    }
}

bool gameOnStart(SDK_RUNTIME *runtime, const cJSON *payload)
{
    (void)payload;
    if (!yahDictHas(runtime->loop->currentWorld, yahHashString("escape_rules"))) return false;
    /* Report missing package assets before a player can enter the room. */
    const char *paths[] = {"server/assets/Configuracion/nivel0.json",
                          "server/assets/Configuracion/nivel1.json", "server/assets/Configuracion/arena.json"};
    for (unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        FILE *asset = fopen(paths[i], "rb");
        if (!asset) { fprintf(stderr, "Missing %s\n", paths[i]); return false; }
        fclose(asset);
    }
    return true;
}

GAME_RESULT gameOnJoin(SDK_RUNTIME *runtime, const char *id)
{
    (void)runtime;
    if (player.connected) return strcmp(player.id, id) ? GAME_REJECT : GAME_ACCEPT;
    if (escapePhase >= ESCAPE_WON) return GAME_REJECT;
    player = (Player){.connected = true};
    memcpy(player.id, id, sizeof(player.id));
    return GAME_ACCEPT;
}

GAME_RESULT gameOnLeave(SDK_RUNTIME *runtime, const char *id)
{
    (void)runtime;
    if (!player.connected || strcmp(player.id, id)) return GAME_REJECT;
    player.connected = false;
    escapePhase = ESCAPE_MENU;
    paused = preview = false;
    closePuzzle();
    iniciarCinematica(&film, SIN_CINEMATICA);
    stopMoving();
    liberarProyectiles(&arena);
    cerrarMotorArena();
    cerrarMotorLaberinto();
    return GAME_ACCEPT;
}

static bool controlAxis(const cJSON *controls, const char *name, int *axis)
{
    return jsonGetInt(controls, name, axis) && *axis >= -1 && *axis <= 1;
}

static bool eventInput(const cJSON *controls)
{
    const char *action;
    if (!jsonGetString(controls, "action", &action)) return false;
    if (!strcmp(action, "answer")) {
        int token, option;
        if (!jsonGetInt(controls, "question", &token) || !jsonGetInt(controls, "option", &option) ||
            option < 1 || option > ESCAPE_ANSWERS) return false;
        if (!paused && film.tipo == SIN_CINEMATICA && question && token == question) answer(option);
    } else if (!strcmp(action, "level")) {
        int level;
        if (!jsonGetInt(controls, "level", &level) || level < 0 || level > 1) return false;
        if (escapePhase == ESCAPE_MENU && film.tipo == SIN_CINEMATICA) resetLevel(level);
    } else if (!strcmp(action, "history")) {
        if (escapePhase == ESCAPE_MENU && film.tipo == SIN_CINEMATICA) {
            preview = true;
            iniciarCinematica(&film, CINE_SALIDA);
        }
    } else if (!strcmp(action, "pause")) {
        if (escapePhase != ESCAPE_MENU || film.tipo != SIN_CINEMATICA) {
            if (escapePhase < ESCAPE_WON) paused = !paused;
            stopMoving();
        }
    } else if (!strcmp(action, "restart")) {
        if (film.tipo != SIN_CINEMATICA && escapePhase < ESCAPE_WON) {
            iniciarCinematica(&film, film.tipo);
            paused = false;
        } else if (escapePhase == ESCAPE_MAZE) {
            resetLevel(maze.nivel);
        } else if (escapePhase == ESCAPE_ARENA) {
            enterArena();
        }
    } else if (!strcmp(action, "back")) {
        if (escapePhase >= ESCAPE_WON) return true;
        if (film.tipo != SIN_CINEMATICA) exitFilm();
        else {
            escapePhase = ESCAPE_MENU;
            paused = false;
            closePuzzle();
            stopMoving();
            cerrarMotorLaberinto();
            cerrarMotorArena();
            liberarProyectiles(&arena);
        }
    } else if (!strcmp(action, "interact")) {
        if (!paused && film.tipo == SIN_CINEMATICA && escapePhase == ESCAPE_MAZE) interact();
    } else if (!strcmp(action, "shoot")) {
        if (!paused && escapePhase == ESCAPE_ARENA) (void)disparar(&arena);
    } else if (!strcmp(action, "reverse")) {
        if (!paused && !question && film.tipo == SIN_CINEMATICA && escapePhase == ESCAPE_MAZE) {
            angle = fmodf(angle + 180, 360);
        }
    } else {
        return false;
    }
    return true;
}

GAME_RESULT gameOnInput(SDK_RUNTIME *runtime, const char *id, uint64_t seq,
                        GAME_INPUT_MODE mode, const cJSON *controls)
{
    if (!player.connected || strcmp(player.id, id)) return GAME_REJECT;
    if (mode == GAME_INPUT_EVENT) {
        if (player.hasEvent && seq <= player.eventSeq) return GAME_ACCEPT;
        if (!eventInput(controls)) return GAME_REJECT;
        player.eventSeq = seq;
        player.hasEvent = true;
    } else {
        int nextForward, nextLateral, nextTurn, nextFire;
        if (player.hasState && seq <= player.stateSeq) return GAME_ACCEPT;
        if (!controlAxis(controls, "forward", &nextForward) || !controlAxis(controls, "lateral", &nextLateral) ||
            !controlAxis(controls, "turn", &nextTurn) || !jsonGetInt(controls, "fire", &nextFire) ||
            nextFire < 0 || nextFire > 1) return GAME_REJECT;
        forward = nextForward;
        lateral = nextLateral;
        turn = nextTurn;
        fire = nextFire;
        player.stateSeq = seq;
        player.hasState = true;
        player.expires = runtime->tick + (uint64_t)(runtime->tickRate + 1) / 2;
    }
    return GAME_ACCEPT;
}

static void stepMaze(float dt)
{
    clockSection -= dt;
    if (maze.nivel == 1) clockLevel -= dt;
    if (clockSection <= 0 || (maze.nivel == 1 && clockLevel <= 0)) {
        defeat(true);
        return;
    }
    if (!question) {
        angle = fmodf(angle + 125 * dt * turn, 360);
        const float rad = angle * PI / 180;
        const float speed = forward || lateral ? 4 / hypotf((float)forward, (float)lateral) : 0;
        const float oldX = maze.jugadorX, oldZ = maze.jugadorZ;
        moverJugador(&maze, (forward * sinf(rad) - lateral * cosf(rad)) * speed,
                      (forward * cosf(rad) + lateral * sinf(rad)) * speed, dt, exitOpen());
        const float dx = maze.jugadorX - oldX, dz = maze.jugadorZ - oldZ;
        walking = hypotf(dx, dz) > .0001f;
        if (walking) {
            stepAngle = atan2f(dx, dz) * 180 / PI;
            stepTime += hypotf(dx, dz) / 4;
        }
        int row = 0, col = 0;
        const int target = nearTarget(&row, &col);
        if (target >= PREGUNTA && target <= ALTAR && !visited[target - PREGUNTA] &&
            (target != ALTAR || cantidadReliquias() == 3)) openPuzzle(target, row, col);
    }
    moverVillano(&maze, dt, exitOpen());
    if (jugadorAlcanzado(&maze)) { defeat(false); return; }
    checkClock -= dt;
    if (checkClock <= 0 && maze.tiempoGracia <= 0) {
        checkClock = .15f;
        const float time = tiempoHastaCaptura(&maze, exitOpen());
        if (time >= 12.5f) armed = true;
        if (armed && time < 10) {
            armed = false;
            stopMoving();
            iniciarCinematica(&film, CINE_ALERTA);
        }
    }
}

static void stepArena(float dt)
{
    arena.angulo = fmodf(arena.angulo - 105 * dt * turn, 360);
    moverJugadorArena(&arena, (float)forward, (float)lateral, dt);
    if (fire) (void)disparar(&arena);
    actualizarCombate(&arena, dt);
    if (arena.estado == VICTORIA) {
        escapePhase = ESCAPE_WON;
        prepararCola(&credits, PROGRAMA_VICTORIA);
    } else if (arena.estado == DERROTA) {
        defeat(false);
    }
}

static bool addProjectiles(YAH_DICT *state)
{
    YAH_VALUE *values = calloc(ESCAPE_PROJECTILES, sizeof(*values));
    if (!values) return false;
    int count = 0;
    for (const Proyectil *p = arena.proyectiles; p && count < ESCAPE_PROJECTILES; p = p->siguiente) {
        const float data[4] = {p->x, p->y, p->z, (float)p->enemigo};
        values[count++] = yahValueFromVec4(data);
    }
    if (yahDictSetArray(state, yahHashString("projectiles"), values, count)) {
        free(values);
        return false;
    }
    return true;
}

bool gameBeforeStep(SDK_RUNTIME *runtime)
{
    const float dt = runtime->loop->fixedDeltaTime;
    if (player.hasState && runtime->tick >= player.expires) stopMoving();
    if (player.connected && !paused) {
        noticeClock = fmaxf(0, noticeClock - dt);
        if (film.tipo != SIN_CINEMATICA) {
            if (actualizarCinematica(&film, dt)) exitFilm();
        } else if (escapePhase == ESCAPE_MAZE) {
            stepMaze(dt);
        } else if (escapePhase == ESCAPE_ARENA) {
            stepArena(dt);
        } else if (escapePhase == ESCAPE_WON) {
            (void)avanzarCola(&credits, dt);
            resultTime = (float)credits.tiempoTotal;
        }
    }
    YAH_DICT *state = yahCreateDict(20);
    if (!state) return false;
    bool ok = putInt(state, "phase", escapePhase) && putInt(state, "film", film.tipo) && putInt(state, "paused", paused) &&
        putVec(state, "clocks", clockSection, clockLevel, film.tiempo, resultTime) && putInt(state, "level", maze.nivel) &&
        putInt(state, "question", question) && putInt(state, "notice", noticeClock > 0 ? notice : 0) &&
        putInt(state, "doors", (int)maze.puertasResueltas) && putInt(state, "relics", relicMask) &&
        putInt(state, "diamond", solvedExit) && putInt(state, "timeout", timeout) &&
        putVec(state, "maze_player", maze.jugadorX, maze.jugadorZ, angle, (float)walking) &&
        putVec(state, "maze_other", maze.villanoX, maze.villanoZ, stepAngle, stepTime);
    if (escapePhase == ESCAPE_ARENA) {
        ok = ok && putVec(state, "arena_player", arena.jugadorX, arena.jugadorZ, arena.angulo, (float)arena.vidaJugador) &&
             putVec(state, "arena_other", arena.villanoX, arena.villanoY, arena.villanoZ, (float)arena.vidaVillano) &&
             putVec(state, "arena_clock", arena.tiempo, arena.tiempoAtaque, 0, 0) && addProjectiles(state);
    }
    if (ok) return publishState(runtime, state);
    yahFreeDict(state);
    return false;
}

static bool publishPuzzle(const SDK_RUNTIME *runtime)
{
    char eventId[37];
    memcpy(eventId, runtime->roomId, sizeof(eventId));
    const unsigned suffix = (unsigned)strtoul(eventId + 28, NULL, 16);
    snprintf(eventId + 28, 9, "%08x", suffix ^ (unsigned)question);
    cJSON *data = cJSON_CreateObject();
    cJSON *answers = cJSON_CreateArray();
    if (!data || !answers || !cJSON_AddNumberToObject(data, "question", question) ||
        !cJSON_AddStringToObject(data, "title", tituloAcertijo()) ||
        !cJSON_AddStringToObject(data, "text", preguntaAcertijo()) || !cJSON_AddItemToObject(data, "answers", answers)) {
        cJSON_Delete(answers);
        cJSON_Delete(data);
        return false;
    }
    for (int i = 0; i < ESCAPE_ANSWERS; i++) {
        cJSON *option = cJSON_CreateString(opcionAcertijo(i));
        if (!option || !cJSON_AddItemToArray(answers, option)) {
            cJSON_Delete(option);
            cJSON_Delete(data);
            return false;
        }
    }
    return gameEmitEvent(runtime, eventId, "puzzle_opened", data, true);
}

bool gameAfterStep(SDK_RUNTIME *runtime)
{
    if (question && question != sentQuestion) {
        if (!publishPuzzle(runtime)) return false;
        sentQuestion = question;
    }
    if (escapePhase < ESCAPE_WON) return true;
    if (!resultTick) {
        const unsigned hold = escapePhase == ESCAPE_WON ? 15 : 8;
        resultTick = runtime->tick + hold * runtime->tickRate;
        player.score = 10 * totalResueltos() + 5 * cantidadReliquias() + (escapePhase == ESCAPE_WON ? 100 : 0);
    }
    return runtime->tick != resultTick || reportResult(runtime, &player, 1);
}

bool gameProjectWorld(const SDK_RUNTIME *runtime, YAH_DICT *copy)
{
    (void)runtime;
    (void)copy;
    return true;
}

void gameOnDestroy(void)
{
    cerrarMotorLaberinto();
    cerrarMotorArena();
    liberarProyectiles(&arena);
}
