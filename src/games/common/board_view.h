#ifndef GAMES_BOARD_VIEW_H
#define GAMES_BOARD_VIEW_H

#include "wire.h"
#include <GL/freeglut.h>

extern const char *const title;
extern const char *const help;
extern const int slots;
extern const bool turns;
extern const bool verticalOnly;

void drawBoard(YAH_DICT *state, int ownSlot);
void box(float x, float y, float w, float h);
void label(float x, float y, const char *text);
void playerColor(int slot, float intensity);

#endif
