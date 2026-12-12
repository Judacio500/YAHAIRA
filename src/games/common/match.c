#include "match.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

Player players[MATCH_SLOTS];
Phase phase;
static int winner = -1;
static uint64_t deadline;
static bool announced;

static int slotOf(const char *id)
{
    for (int i = 0; i < capacity; i++) {
        if (players[i].connected && !strcmp(players[i].id, id)) return i;
    }
    return -1;
}

int connectedPlayers(void)
{
    int count = 0;
    for (int i = 0; i < capacity; i++) count += players[i].connected;
    return count;
}

int highestScore(void)
{
    int best = -1;
    bool tied = false;
    for (int i = 0; i < capacity; i++) {
        if (!players[i].connected) continue;
        if (best < 0 || players[i].score > players[best].score) {
            best = i;
            tied = false;
        } else if (players[i].score == players[best].score) {
            tied = true;
        }
    }
    return tied ? -1 : best;
}

bool gameOnStart(SDK_RUNTIME *runtime, const cJSON *payload)
{
    (void)payload;
    return yahDictHas(runtime->loop->currentWorld, yahHashString(sceneKey));
}

GAME_RESULT gameOnJoin(SDK_RUNTIME *runtime, const char *id)
{
    (void)runtime;
    if (slotOf(id) >= 0) return GAME_ACCEPT;
    if (phase >= PLAYING) return GAME_REJECT;
    const uint32_t hash = yahHashString(id);
    if (!hash) return GAME_REJECT;
    for (int i = 0; i < capacity; i++) {
        if (players[i].connected && yahHashString(players[i].id) == hash) return GAME_REJECT;
    }
    for (int i = 0; i < capacity; i++) {
        if (players[i].connected) continue;
        players[i] = (Player){.connected = true};
        memcpy(players[i].id, id, sizeof(players[i].id));
        return GAME_ACCEPT;
    }
    return GAME_REJECT;
}

GAME_RESULT gameOnLeave(SDK_RUNTIME *runtime, const char *id)
{
    (void)runtime;
    const int slot = slotOf(id);
    if (slot < 0) return GAME_REJECT;
    if (phase < PLAYING) {
        players[slot] = (Player){0};
    } else {
        players[slot].connected = false;
        if (phase == PLAYING) dropPlayer(slot);
    }
    return GAME_ACCEPT;
}

GAME_RESULT gameOnInput(SDK_RUNTIME *runtime, const char *id, uint64_t seq,
                        GAME_INPUT_MODE mode, const cJSON *controls)
{
    int x, y;
    const int slot = slotOf(id);
    if (slot < 0 || !jsonGetInt(controls, "move_x", &x) || !jsonGetInt(controls, "move_y", &y) ||
        x < -1 || x > 1 || y < -1 || y > 1) return GAME_REJECT;
    Player *p = &players[slot];
    bool *seen = mode == GAME_INPUT_STATE ? &p->hasState : &p->hasEvent;
    uint64_t *last = mode == GAME_INPUT_STATE ? &p->stateSeq : &p->eventSeq;
    if (*seen && seq <= *last) return GAME_ACCEPT;
    if (phase == FINISHED) return GAME_ACCEPT;
    if (!acceptControl(slot, mode, x, y)) return GAME_REJECT;
    *seen = true;
    *last = seq;
    if (mode == GAME_INPUT_STATE) p->expires = runtime->tick + (uint64_t)(runtime->tickRate + 1) / 2;
    return GAME_ACCEPT;
}

void endMatch(int winnerSlot)
{
    phase = FINISHED;
    winner = winnerSlot;
}

bool gameBeforeStep(SDK_RUNTIME *runtime)
{
    const int connected = connectedPlayers();
    const uint64_t tick = runtime->tick;
    if (phase < PLAYING && connected < 2) phase = WAITING;
    if (phase == WAITING && connected >= 2) {
        phase = COUNTDOWN;
        deadline = tick + 5u * runtime->tickRate;
    }
    if (phase == COUNTDOWN && tick >= deadline) {
        phase = PLAYING;
        startMatch();
    }
    if (phase == PLAYING) {
        for (int i = 0; i < capacity; i++) {
            if (players[i].hasState && tick >= players[i].expires) players[i].x = players[i].y = 0;
        }
        if (connected == 1) endMatch(highestScore());
        else if (connected >= 2) stepMatch(runtime->loop->fixedDeltaTime);
    }

    YAH_DICT *state = yahCreateDict(2 * capacity + 8);
    if (!state) return false;
    bool ok = putInt(state, "phase", phase) && putInt(state, "winner", winner) &&
        putInt(state, "countdown", phase == COUNTDOWN ?
               (int)((deadline - tick + runtime->tickRate - 1) / runtime->tickRate) : 0);
    for (int i = 0; ok && i < capacity; i++) {
        char key[32];
        snprintf(key, sizeof(key), "player_%d", i);
        ok = yahDictSetHash(state, yahHashString(key), players[i].connected ? yahHashString(players[i].id) : 0) == 0;
        snprintf(key, sizeof(key), "score_%d", i);
        ok = ok && putInt(state, key, players[i].score);
    }
    if (ok && projectMatch(state)) return publishState(runtime, state);
    yahFreeDict(state);
    return false;
}

bool gameAfterStep(SDK_RUNTIME *runtime)
{
    if (phase != FINISHED) return true;
    if (!announced) {
        announced = true;
        deadline = runtime->tick + 4u * runtime->tickRate;
        return reportWinner(runtime, winner);
    }
    return runtime->tick != deadline || reportResult(runtime, players, capacity);
}

bool gameProjectWorld(const SDK_RUNTIME *runtime, YAH_DICT *copy)
{
    (void)runtime;
    (void)copy;
    return true;
}

void gameOnDestroy(void) { }
