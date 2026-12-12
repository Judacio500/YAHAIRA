#include "match.h"
#include "rules.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int capacity = 4;
const char *const sceneKey = "snake_rules";
typedef struct { int x, y; } Cell;
static struct {
    Cell body[SNAKE_MAX];
    int length, dx, dy, turnX, turnY;
    bool turnQueued, alive;
} snakes[MATCH_SLOTS];
static Cell food = {-1, -1};
static float elapsed, moveClock;
static uint32_t rng = 0x54b21d19u;

static bool same(Cell a, Cell b) { return a.x == b.x && a.y == b.y; }

static bool occupied(Cell cell)
{
    for (int i = 0; i < capacity; i++) {
        if (!snakes[i].alive) continue;
        for (int j = 0; j < snakes[i].length; j++) {
            if (same(cell, snakes[i].body[j])) return true;
        }
    }
    return false;
}

static bool placeFood(void)
{
    rng = 1664525u * rng + 1013904223u;
    const int cells = SNAKE_WIDTH * SNAKE_HEIGHT;
    for (int i = 0; i < cells; i++) {
        const int index = (int)(rng % (uint32_t)cells + i) % cells;
        const Cell cell = {index % SNAKE_WIDTH, index / SNAKE_WIDTH};
        if (!occupied(cell)) {
            food = cell;
            return true;
        }
    }
    return false;
}

void startMatch(void)
{
    const Cell starts[] = {{4, 2}, {13, 9}, {13, 2}, {4, 9}};
    for (int i = 0; i < capacity; i++) {
        if (!players[i].connected) continue;
        rng ^= yahHashString(players[i].id);
        snakes[i].alive = true;
        snakes[i].length = 3;
        snakes[i].dx = starts[i].x < SNAKE_WIDTH / 2 ? 1 : -1;
        for (int j = 0; j < 3; j++) {
            snakes[i].body[j] = (Cell){starts[i].x - j * snakes[i].dx, starts[i].y};
        }
    }
    (void)placeFood();
}

void dropPlayer(int slot) { snakes[slot].alive = false; }

bool acceptControl(int slot, GAME_INPUT_MODE mode, int x, int y)
{
    if (mode != GAME_INPUT_EVENT || abs(x) + abs(y) != 1) return false;
    if (snakes[slot].alive && !snakes[slot].turnQueued &&
        x * snakes[slot].dx + y * snakes[slot].dy == 0) {
        snakes[slot].turnQueued = true;
        snakes[slot].turnX = x;
        snakes[slot].turnY = -y;
    }
    return true;
}

void stepMatch(float dt)
{
    elapsed += dt;
    moveClock += dt;
    if (elapsed >= 90) {
        endMatch(highestScore());
        return;
    }
    if (moveClock < 0.28f) return;
    moveClock -= 0.28f;

    Cell targets[MATCH_SLOTS];
    bool crashed[MATCH_SLOTS] = {0};
    for (int i = 0; i < capacity; i++) {
        if (!snakes[i].alive) continue;
        if (snakes[i].turnQueued) {
            snakes[i].dx = snakes[i].turnX;
            snakes[i].dy = snakes[i].turnY;
            snakes[i].turnQueued = false;
        }
        const Cell head = snakes[i].body[0];
        const Cell next = {head.x + snakes[i].dx, head.y + snakes[i].dy};
        targets[i] = next;
        crashed[i] = next.x < 0 || next.x >= SNAKE_WIDTH || next.y < 0 || next.y >= SNAKE_HEIGHT || occupied(next);
        for (int j = 0; j < i; j++) {
            if (snakes[j].alive && same(targets[j], next)) crashed[i] = crashed[j] = true;
        }
    }
    int survivors = 0, last = -1;
    bool ate = false;
    for (int i = 0; i < capacity; i++) {
        if (!snakes[i].alive) continue;
        if (crashed[i]) {
            snakes[i].alive = false;
            continue;
        }
        if (same(targets[i], food)) {
            ++players[i].score;
            ate = true;
            if (snakes[i].length < SNAKE_MAX) ++snakes[i].length;
        }
        memmove(snakes[i].body + 1, snakes[i].body,
                (size_t)(snakes[i].length - 1) * sizeof(Cell));
        snakes[i].body[0] = targets[i];
        last = i;
        ++survivors;
    }
    if (survivors <= 1) {
        if (last >= 0) players[last].score += 5;
        endMatch(last >= 0 ? last : highestScore());
    } else if (ate && !placeFood()) {
        endMatch(highestScore());
    }
}

bool projectMatch(YAH_DICT *world)
{
    if (!putVec(world, "food", (float)food.x, (float)food.y, 0, 0) ||
        !putInt(world, "seconds", phase == WAITING ? 0 : (int)ceilf(90 - elapsed))) return false;
    for (int i = 0; i < capacity; ++i) {
        if (!snakes[i].alive) continue;
        /* Three 8-bit cell indexes per integer. Zero padding is ignored using length. */
        const int length = snakes[i].length;
        const int words = 1 + (length + 2) / 3;
        YAH_VALUE *values = calloc((size_t)words, sizeof(*values));
        if (!values) return false;
        values[0] = yahValueFromInt(length);
        for (int offset = 0; offset < length; offset += 3) {
            int packed = 0;
            for (int j = 0; j < 3 && offset + j < length; j++) {
                const Cell cell = snakes[i].body[offset + j];
                packed |= (cell.x + cell.y * SNAKE_WIDTH) << (8 * j);
            }
            values[1 + offset / 3] = yahValueFromInt(packed);
        }
        char name[32];
        snprintf(name, sizeof(name), "snake_%d", i);
        if (yahDictSetArray(world, yahHashString(name), values, words)) {
            free(values);
            return false;
        }
    }
    return true;
}
