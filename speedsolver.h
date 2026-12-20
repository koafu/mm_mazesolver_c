#pragma once

#include <stdbool.h>

#include "config.h"
#include "mazesolver.h"

#define NUM_VERT_EDGES   (MAZE_SIZE * (MAZE_SIZE - 1))          // 240
#define NUM_HORIZ_EDGES  ((MAZE_SIZE - 1) * MAZE_SIZE)          // 240
#define NUM_VERTICES     (NUM_VERT_EDGES + NUM_HORIZ_EDGES)     // 480
#define NUM_STATES       (NUM_VERTICES * NUM_DIRECTIONS)        // 3840

#define HALF_CELL_COST 5
#define DIAG_COST 7
#define STRAIGHT_COST 10

#define PENALTY_45 5
#define PENALTY_90 30

typedef struct Vertex Vertex;

typedef struct Vertex {
    int gx;
    int gy;
    Direction dir;          // incoming direction into this edge midpoint (backward search)
    int dist;
    int heap_index;
    bool open;
    struct Vertex *prev;
} Vertex;

static inline int s_index(int edge_idx, Direction dir) {
    return edge_idx * NUM_DIRECTIONS + dir;
}

static inline int turn_penalty(int turn_steps) {
    switch (turn_steps) {
        case 0: return 0;
        case 1: return PENALTY_45;
        case 2: return PENALTY_90;
        default: return MAX_DIST;
    }
}

int v_index(int gx, int gy);
void init_vertices(Vertex graph[NUM_STATES], const Maze *maze);

// Binary min-heap implementation
typedef struct {
    Vertex *arr[NUM_STATES];            // stack array allocation - heap is contained within
    int size;                           // number of elements in heap
} MinHeap;

bool dijkstra(Vertex graph[NUM_STATES], const int sources[][2], int num_sources);