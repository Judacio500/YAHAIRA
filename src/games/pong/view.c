#include "board_view.h"
#include <math.h>

const char *const title = "Pong | Rebote";
const char *const help = "W / S o flechas para mover la paleta    |    Esc para salir";
const int slots = 2;
const bool turns = false, verticalOnly = true;

void drawBoard(YAH_DICT *state, int ownSlot)
{
    const float *court = vector(state, "court");
    if (!court) return;
    glPushMatrix();
    glTranslatef(48, 57, 0);
    glScalef(54, 48, 1);
    glColor3f(.12f, .16f, .23f);
    box(0, 0, 16, 10);
    glColor3f(.23f, .30f, .39f);
    for (int i = 0; i < 10; i++) box(7.985f, i + .15f, .03f, .55f);
    for (int i = 0; i < 2; i++) {
        playerColor(i, ownSlot == i ? 1 : .72f);
        box(i == 0 ? .58f : 15.15f, court[2 + i] - 1.2f, .27f, 2.4f);
    }
    glColor3f(.97f, .97f, 1);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(court[0], court[1]);
    for (int i = 0; i <= 24; i++) {
        const float angle = i * 6.2831853f / 24;
        glVertex2f(court[0] + .18f * cosf(angle), court[1] + .18f * sinf(angle));
    }
    glEnd();
    glPopMatrix();
}
