#pragma once

#include <stdbool.h>

#include "config.h"
#include "maze.h"

typedef struct {
    int x;
    int y;
    Direction heading;
} Mouse; 

void init_mouse(Mouse *mouse);
void sense_walls(Mouse *mouse, Maze *maze);

int min_index(int arr[], int size);

bool traverse(Mouse *mouse, Maze *maze);