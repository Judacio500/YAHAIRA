#include "board_view.h"
#include "view_adapter.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static VIEW view;
static bool keys[256], arrows[4];
static unsigned frames;
static bool inputFailed;

void box(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void label(float x, float y, const char *text)
{
    glRasterPos2f(x, y);
    while (*text) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, (unsigned char)*text++);
}

void playerColor(int slot, float intensity)
{
    static const float colors[][3] = {{.38f,.91f,.76f}, {.98f,.61f,.44f}, {.60f,.70f,1}, {.99f,.84f,.40f}};
    glColor3f(colors[slot][0] * intensity, colors[slot][1] * intensity, colors[slot][2] * intensity);
}

static void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT);
    YAH_DICT *state = yahDictGetDict(view.world, yahHashString("match"));
    const uint32_t own = yahHashString(view.playerId);
    int ownSlot = -1;
    if (state) {
        for (int i = 0; i < slots; i++) {
            char key[32];
            snprintf(key, sizeof(key), "player_%d", i);
            const uint32_t *hash = yahDictGetHash(state, yahHashString(key));
            if (hash && *hash == own) ownSlot = i;
        }
        drawBoard(state, ownSlot);
    }
    glColor3f(.94f, .96f, 1);
    label(48, 611, title);
    glColor3f(.68f, .75f, .82f);
    label(48, 26, help);
    if (state) {
        char text[96];
        const int phase = number(state, "phase");
        const int winner = number(state, "winner");
        if (phase == 0) snprintf(text, sizeof(text), "Esperando a otro jugador...");
        else if (phase == 1) snprintf(text, sizeof(text), "La partida comienza en %d", number(state, "countdown"));
        else if (phase == 2) snprintf(text, sizeof(text), "Tiempo  %d s", number(state, "seconds"));
        else if (winner < 0) snprintf(text, sizeof(text), "Empate");
        else if (winner == ownSlot) snprintf(text, sizeof(text), "Ganaste la partida");
        else snprintf(text, sizeof(text), "Gana J%d", winner + 1);
        glColor3f(.94f, .96f, 1);
        label(370, 611, text);
        for (int i = 0; i < slots; i++) {
            char key[32];
            snprintf(key, sizeof(key), "player_%d", i);
            const uint32_t *hash = yahDictGetHash(state, yahHashString(key));
            if (!hash || !*hash) continue;
            snprintf(key, sizeof(key), "score_%d", i);
            snprintf(text, sizeof(text), "J%d%s   %d", i + 1, i == ownSlot ? " (tu)" : "", number(state, key));
            playerColor(i, 1);
            label(48 + i * 226, 568, text);
        }
    }
    glutSwapBuffers();
}

static void reshape(int w, int h)
{
    if (w < 1 || h < 1) return;
    int viewportW = w, viewportH = w * 650 / 960;
    if (viewportH > h) {
        viewportW = h * 960 / 650;
        viewportH = h;
    }
    glViewport((w - viewportW) / 2, (h - viewportH) / 2, viewportW, viewportH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 960, 0, 650, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void sendControl(bool reliable, int dx, int dy)
{
    cJSON *controls = cJSON_CreateObject();
    const bool sent = controls && cJSON_AddNumberToObject(controls, "move_x", dx) &&
        cJSON_AddNumberToObject(controls, "move_y", dy) && viewInput(&view, reliable, controls);
    cJSON_Delete(controls);
    if (!sent) inputFailed = true;
}

static void direction(int key, bool held)
{
    if (key < GLUT_KEY_LEFT || key > GLUT_KEY_DOWN) return;
    const int index = key - GLUT_KEY_LEFT;
    arrows[index] = held;
    if (held && turns) {
        sendControl(true, (key == GLUT_KEY_RIGHT) - (key == GLUT_KEY_LEFT),
                    (key == GLUT_KEY_UP) - (key == GLUT_KEY_DOWN));
    }
}

static void specialDown(int key, int x, int y) { (void)x; (void)y; direction(key, true); }
static void specialUp(int key, int x, int y) { (void)x; (void)y; direction(key, false); }
static void down(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    if (key == 27) { glutLeaveMainLoop(); return; }
    key = (unsigned char)tolower(key);
    keys[key] = true;
    if (turns && (key == 'w' || key == 'a' || key == 's' || key == 'd')) {
        sendControl(true, (key == 'd') - (key == 'a'), (key == 'w') - (key == 's'));
    }
}

static void up(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    keys[tolower(key)] = false;
}

static void timer(int unused)
{
    (void)unused;
    if (inputFailed || !viewPoll(&view, NULL, NULL)) {
        if (inputFailed) view.failed = true;
        glutLeaveMainLoop();
        return;
    }
    if (!turns && frames++ % 3 == 0) {
        const int dx = (keys['d'] || arrows[GLUT_KEY_RIGHT - GLUT_KEY_LEFT]) -
                       (keys['a'] || arrows[GLUT_KEY_LEFT - GLUT_KEY_LEFT]);
        const int dy = (keys['w'] || arrows[GLUT_KEY_UP - GLUT_KEY_LEFT]) -
                       (keys['s'] || arrows[GLUT_KEY_DOWN - GLUT_KEY_LEFT]);
        sendControl(false, verticalOnly ? 0 : dx, dy);
    }
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

int main(int argc, char **argv)
{
    if (!viewOpen(&view)) { fputs("Invalid init_view\n", stderr); _Exit(1); }
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(960, 650);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutCreateWindow(title);
    glClearColor(.05f, .07f, .105f, 1);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(down);
    glutKeyboardUpFunc(up);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutIgnoreKeyRepeat(1);
    if (!viewReady(&view)) { viewClose(&view); _Exit(2); }
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    _Exit(viewClose(&view) ? 0 : 3);
}
