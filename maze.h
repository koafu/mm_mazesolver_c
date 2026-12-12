#pragma once

#include <stdbool.h>

#include "config.h"

typedef struct {
    int x;
    int y;
    int dist;
    WallType walls[NUM_DIRECTIONS];
    bool explored;
} Cell;

typedef struct {
    Cell cells[MAZE_SIZE][MAZE_SIZE];
    int coverage;
} Maze;

void init_grid_colours();
void init_maze_cells(Maze *maze);
void reset_maze_cells(const int targets[][2], int num_targets, Maze *maze);
void set_wall(Maze *maze, int x, int y, Direction dir, WallType type);
void init_maze_walls(Maze *maze);
void update_grid_walls(Maze *maze);
void update_grid_text(Maze *maze);
void update_grid_colours(Maze *maze);
void flood_fill(const int targets[][2], int num_targets, Maze *maze, bool opt);
bool is_maze_solved(Maze *maze);
bool is_maze_covered(Maze *maze);
void reconstruct_path(const Maze *maze);