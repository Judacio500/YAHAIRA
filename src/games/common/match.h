#ifndef GAMES_MATCH_H
#define GAMES_MATCH_H

#include "game_adapter.h"
#include "wire.h"

#define MATCH_SLOTS 4

typedef enum { WAITING, COUNTDOWN, PLAYING, FINISHED } Phase;

typedef struct {
    char id[37];
    int score;
    bool connected;
    int x, y;
    uint64_t stateSeq, eventSeq;
    uint64_t expires;
    bool hasState, hasEvent;
} Player;

extern Player players[MATCH_SLOTS];
extern Phase phase;
extern const int capacity;
extern const char *const sceneKey;

/* Implemented by each multiplayer game. All coordinates are game-defined. */
void startMatch(void);
void stepMatch(float dt);
void dropPlayer(int slot);
bool acceptControl(int slot, GAME_INPUT_MODE mode, int x, int y);
bool projectMatch(YAH_DICT *world);
void endMatch(int winnerSlot); /* -1 is a draw. */
int connectedPlayers(void);
int highestScore(void);

bool publishState(SDK_RUNTIME *runtime, YAH_DICT *state); /* Consumes state. */
bool reportResult(const SDK_RUNTIME *runtime, const Player *roster, int count);
bool reportWinner(const SDK_RUNTIME *runtime, int winnerSlot);

#endif
