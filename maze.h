#pragma once

#include <stdbool.h>

#include "config.h"
#include "mouse.h"

typedef enum {
    NOWALL = 0,
    WALL,
    VIRTUAL
} WallType;

typedef struct {
    int x;
    int y;
    int dist;
    WallType walls[NUM_DIRECTIONS];
    bool explored;
} Cell;

typedef struct {
    Cell cells[MAZE_SIZE][MAZE_SIZE];
} Maze;

void init_grid_colours();
void init_maze_cells(Maze *maze);
void reset_maze_cells(Maze *maze);
void set_wall(Maze *maze, int x, int y, Direction dir, WallType type);
void init_maze_walls(Maze *maze, Mouse *mouse);
void upgrade_grid_walls(Maze *maze);
void upgrade_grid_text(Maze *maze);
void upgrade_grid_colours(Maze *maze);
void flood_fill(int goal_pos[4][2], Maze *maze, bool opt); // to change, accept any target. include size of target
void reconstruct_path(Maze *maze);