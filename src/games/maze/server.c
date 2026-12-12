#include "match.h"
#include "rules.h"
#include <math.h>
#include <stdio.h>

const int capacity = 4;
const char *const sceneKey = "maze_rules";
static float x[MATCH_SLOTS], y[MATCH_SLOTS], elapsed;
static unsigned keys[MATCH_SLOTS];

void startMatch(void)
{
    for (int row = 0; row < MAZE_HEIGHT; row++) {
        for (int col = 0; col < MAZE_WIDTH; col++) {
            const int slot = mazeMap[row][col] - '1';
            if (slot >= 0 && slot < capacity) {
                x[slot] = col + 0.5f;
                y[slot] = row + 0.5f;
            }
        }
    }
}

void dropPlayer(int slot) { (void)slot; }

bool acceptControl(int slot, GAME_INPUT_MODE mode, int dx, int dy)
{
    if (mode != GAME_INPUT_STATE) return false;
    players[slot].x = dx;
    players[slot].y = dy;
    return true;
}

static bool passable(float px, float py)
{
    const float radius = 0.23f;
    const int left = (int)floorf(px - radius), right = (int)floorf(px + radius);
    const int top = (int)floorf(py - radius), bottom = (int)floorf(py + radius);
    if (left < 0 || right >= MAZE_WIDTH || top < 0 || bottom >= MAZE_HEIGHT) return false;
    return mazeMap[top][left] != '#' && mazeMap[top][right] != '#' &&
           mazeMap[bottom][left] != '#' && mazeMap[bottom][right] != '#';
}

void stepMatch(float dt)
{
    elapsed += dt;
    int winners = 0, finalSlot = -1;
    for (int i = 0; i < capacity; i++) {
        if (!players[i].connected) continue;
        const int dx = players[i].x, dy = players[i].y;
        const float speed = dx && dy ? 2.4f : 3.4f;
        const float nx = x[i] + dx * speed * dt, ny = y[i] - dy * speed * dt;
        if (passable(nx, y[i])) x[i] = nx;
        if (passable(x[i], ny)) y[i] = ny;
        const char cell = mazeMap[(int)y[i]][(int)x[i]];
        if (cell >= 'A' && cell < 'A' + MAZE_KEYS) {
            const unsigned key = 1u << (cell - 'A');
            if (!(keys[i] & key)) ++players[i].score;
            keys[i] |= key;
        }
        if (cell == 'G' && keys[i] == (1u << MAZE_KEYS) - 1) {
            players[i].score += 3;
            finalSlot = i;
            winners++;
        }
    }
    if (winners) endMatch(winners == 1 ? finalSlot : -1);
    else if (elapsed >= 120) endMatch(highestScore());
}

bool projectMatch(YAH_DICT *world)
{
    if (!putInt(world, "seconds", (int)ceilf(120 - elapsed))) return false;
    for (int i = 0; i < capacity; i++) {
        if (!players[i].connected || phase < PLAYING) continue;
        char key[32];
        snprintf(key, sizeof(key), "racer_%d", i);
        if (!putVec(world, key, x[i], y[i], (float)keys[i], 0)) return false;
    }
    return true;
}
