#ifndef MAZE_RULES_H
#define MAZE_RULES_H

enum { MAZE_WIDTH = 15, MAZE_HEIGHT = 11, MAZE_KEYS = 3 };
static const char mazeMap[MAZE_HEIGHT][MAZE_WIDTH + 1] = {
    "###############",
    "#1...#...#...2#",
    "#.#.#.#.#.#.#.#",
    "#.#...A...#...#",
    "#.###.#.#.###.#",
    "#B....#G#....C#",
    "#.#.#.#.#.#.#.#",
    "#...#.....#...#",
    "#.#.###.###.#.#",
    "#3...........4#",
    "###############"
};

#endif
