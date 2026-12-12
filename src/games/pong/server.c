#include "match.h"
#include <math.h>

const int capacity = 2;
const char *const sceneKey = "pong_rules";
static float paddles[2] = {5, 5};
static float x = 8, y = 5, vx, vy, serve, remaining;
static int direction = 1;

static void resetBall(void)
{
    x = 8;
    y = 5;
    vx = 7 * direction;
    vy = direction * 2.3f;
    serve = 0.7f;
    direction = -direction;
}

void startMatch(void)
{
    remaining = 90;
    resetBall();
}

void dropPlayer(int slot) { (void)slot; }

bool acceptControl(int slot, GAME_INPUT_MODE mode, int dx, int dy)
{
    if (mode != GAME_INPUT_STATE || dx) return false;
    players[slot].y = dy;
    return true;
}

void stepMatch(float dt)
{
    remaining -= dt;
    if (remaining <= 0) {
        endMatch(highestScore());
        return;
    }
    for (int i = 0; i < capacity; i++) {
        paddles[i] = fmaxf(1.2f, fminf(8.8f, paddles[i] + players[i].y * 7 * dt));
    }
    if (serve > 0) {
        serve -= dt;
        return;
    }
    const float oldX = x;
    x += vx * dt;
    y += vy * dt;
    if (y < 0.18f || y > 9.82f) {
        y = y < 0.18f ? 0.36f - y : 19.64f - y;
        vy = -vy;
    }
    const bool left = vx < 0;
    const float edge = left ? 1.03f : 14.97f;
    const int slot = left ? 0 : 1;
    if ((left ? oldX >= edge && x <= edge : oldX <= edge && x >= edge) &&
        fabsf(y - paddles[slot]) <= 1.38f) {
        const float aim = (y - paddles[slot]) / 1.38f;
        x = 2 * edge - x;
        vx = (left ? 1 : -1) * fminf(18, fabsf(vx) + 0.8f);
        vy = aim * 8 + players[slot].y * 2.2f;
    }
    if (x < -0.2f || x > 16.2f) {
        const int scorer = x < 0 ? 1 : 0;
        if (++players[scorer].score == 7) endMatch(scorer);
        else resetBall();
    }
}

bool projectMatch(YAH_DICT *world)
{
    return putVec(world, "court", x, y, paddles[0], paddles[1]) &&
           putInt(world, "seconds", (int)ceilf(remaining));
}
