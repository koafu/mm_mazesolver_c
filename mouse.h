#pragma once

#include <stdbool.h>

#include "config.h"
#include "maze.h"
#include "pathfinder.h"

typedef struct {
    int x;
    int y;
    Direction heading;
} Mouse; 

void init_mouse(Mouse *mouse);
bool sense_walls(Mouse *mouse, Maze *maze);

bool is_at_goal(Mouse *mouse);
bool is_at_start(Mouse *mouse);

bool traverse(Mouse *mouse, Maze *maze);
bool follow(Mouse *mouse, const Maze *maze);