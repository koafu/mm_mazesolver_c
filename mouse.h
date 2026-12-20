#pragma once

#include <stdbool.h>

#include "config.h"
#include "mazesolver.h"
#include "speedsolver.h"

typedef struct {
    int x;
    int y;
    int gx;
    int gy;
    Direction heading;
    const Vertex *curr_vertex;
} Mouse; 

void init_mouse(Mouse *mouse);
bool sense_walls(Mouse *mouse, Maze *maze);

bool is_at_goal(Mouse *mouse);
bool is_at_start(Mouse *mouse);

bool traverse(Mouse *mouse, Maze *maze);
bool follow(Mouse *mouse, const Maze *maze);
bool graph_traverse(Mouse *mouse, const Vertex graph[NUM_STATES],
                    const int targets[][2], int num_targets);