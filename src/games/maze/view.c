#include "board_view.h"
#include "rules.h"
#include <stdio.h>

const char *const title = "Laberinto | Tres llaves";
const char *const help = "WASD o flechas para moverte    |    Recoge A, B y C y llega a la salida    |    Esc para salir";
const int slots = 4;
const bool turns = false, verticalOnly = false;

void drawBoard(YAH_DICT *state, int ownSlot)
{
    unsigned ownKeys = 0;
    if (ownSlot >= 0) {
        char key[32];
        snprintf(key, sizeof(key), "racer_%d", ownSlot);
        const float *data = vector(state, key);
        if (data) ownKeys = (unsigned)data[2];
    }
    glPushMatrix();
    glTranslatef(165, 56, 0);
    glScalef(42, 44, 1);
    for (int row = 0; row < MAZE_HEIGHT; row++) {
        for (int x = 0; x < MAZE_WIDTH; x++) {
            const int y = MAZE_HEIGHT - 1 - row;
            const char cell = mazeMap[row][x];
            const bool wall = cell == '#';
            glColor3f(wall ? .22f : .10f, wall ? .29f : .15f, wall ? .42f : .20f);
            box(x + .02f, y + .02f, .96f, .96f);
            if (cell == 'G' || (cell >= 'A' && cell < 'A' + MAZE_KEYS)) {
                const bool available = cell == 'G' ? ownKeys == (1u << MAZE_KEYS) - 1 :
                    !(ownKeys & (1u << (cell - 'A')));
                const char name[2] = {cell == 'G' ? '>' : cell, 0};
                glColor3f(available ? .98f : .39f, available ? .82f : .42f, .38f);
                label(x + .36f, y + .35f, name);
            }
        }
    }
    for (int i = 0; i < slots; i++) {
        char key[32];
        snprintf(key, sizeof(key), "racer_%d", i);
        const float *data = vector(state, key);
        if (!data) continue;
        playerColor(i, i == ownSlot ? 1 : .70f);
        box(data[0] - .21f, MAZE_HEIGHT - data[1] - .21f, .42f, .42f);
    }
    glPopMatrix();
}
