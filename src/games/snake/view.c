#include "board_view.h"
#include "rules.h"
#include <stdio.h>

const char *const title = "Snake | Huellas";
const char *const help = "WASD o flechas para girar    |    Come fruta y sobrevive    |    Esc para salir";
const int slots = 4;
const bool turns = true, verticalOnly = false;

void drawBoard(YAH_DICT *state, int ownSlot)
{
    glPushMatrix();
    glTranslatef(102, 49, 0);
    glScalef(42, 41, 1);
    for (int y = 0; y < SNAKE_HEIGHT; y++) {
        for (int x = 0; x < SNAKE_WIDTH; x++) {
            const float tint = ((x + y) % 2) * .025f;
            glColor3f(.11f + tint, .16f + tint, .21f + tint);
            box(x, y, 1, 1);
        }
    }
    const float *food = vector(state, "food");
    if (food && food[0] >= 0) {
        glColor3f(1, .34f, .60f);
        box(food[0] + .25f, SNAKE_HEIGHT - 1 - food[1] + .25f, .5f, .5f);
    }
    for (int i = 0; i < slots; i++) {
        char name[32];
        int words = 0;
        snprintf(name, sizeof(name), "snake_%d", i);
        const YAH_VALUE *data = yahDictGetArray(state, yahHashString(name), &words);
        if (!data || words < 2 || data[0].type != YAH_TYPE_INT) continue;
        const int length = data[0].data.i;
        if (length < 1 || length > SNAKE_MAX || words != 1 + (length + 2) / 3) continue;
        for (int j = 0; j < length; j++) {
            const YAH_VALUE *word = &data[1 + j / 3];
            if (word->type != YAH_TYPE_INT) continue;
            const unsigned cell = ((unsigned)word->data.i >> (8 * (j % 3))) & 255u;
            const int x = (int)(cell % SNAKE_WIDTH), y = SNAKE_HEIGHT - 1 - (int)(cell / SNAKE_WIDTH);
            playerColor(i, j == 0 ? 1 : i == ownSlot ? .8f : .60f);
            box(x + .09f, y + .09f, .82f, .82f);
        }
    }
    glPopMatrix();
}
