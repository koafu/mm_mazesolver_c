#pragma once

#define MAZE_SIZE 16
#define NUM_MAZE_CELLS (MAZE_SIZE * MAZE_SIZE)
#define MIN_HEAP_CAPACITY (MAZE_SIZE * MAZE_SIZE)
#define MAX_CELL_VALUE 9999
#define MAX_EDGE_COST 9999
#define NUM_GOAL_CELLS 4
#define NUM_DIRECTIONS_EXT 8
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
    EAST,
    SOUTH,
    WEST,
    NUM_DIRECTIONS
} Direction;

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