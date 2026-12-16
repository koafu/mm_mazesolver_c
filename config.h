#pragma once

#include <stdbool.h>

#define MAZE_SIZE 16
#define NUM_MAZE_CELLS (MAZE_SIZE * MAZE_SIZE)
#define MAX_CELL_VALUE 999
#define MAX_DIST 99999
#define NUM_GOAL_CELLS 4
#define NUM_CARDINALS 4
#define COVERAGE_THRESHOLD_PCT 95 

typedef enum {
    SEARCH_GOAL = 0,
    RETURN_START,
    RETURN_EXPLORE,
    SPEED_RUN_BFS,
    SPEED_RUN_DJK,
    DONE
} State;

typedef enum {
    NORTH = 0,
    NORTHEAST,
    EAST,
    SOUTHEAST,
    SOUTH,
    SOUTHWEST,
    WEST,
    NORTHWEST,
    NUM_DIRECTIONS
} Direction;

static inline bool dir_is_diagonal(Direction d) {
    return (d & 1) != 0;
}

static inline int dir_turn_steps(Direction from, Direction to) {
    int diff = (to - from + NUM_DIRECTIONS) % NUM_DIRECTIONS;
    return (diff > 4) ? (NUM_DIRECTIONS - diff) : diff;
}

typedef enum {
    NOWALL = 0,
    WALL,
    VIRTUAL
} WallType;

extern const char compass[NUM_DIRECTIONS];
extern const int compass_dx[NUM_DIRECTIONS];
extern const int compass_dy[NUM_DIRECTIONS];

extern const int start_pos[2];
extern const int goal_pos[NUM_GOAL_CELLS][2];

void log_msg(char* text);