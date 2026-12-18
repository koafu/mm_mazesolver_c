#pragma once

#include <stdbool.h>

#include "config.h"
#include "mazesolver.h"

#define NUM_VERT_EDGES   (MAZE_SIZE * (MAZE_SIZE - 1))          // 240
#define NUM_HORIZ_EDGES  ((MAZE_SIZE - 1) * MAZE_SIZE)          // 240
#define NUM_VERTICES     (NUM_VERT_EDGES + NUM_HORIZ_EDGES)     // 480

#define HALF_CELL_COST 5
#define DIAG_COST 7
#define STRAIGHT_COST 10

typedef struct Vertex Vertex;

typedef struct Vertex {
    int gx;
    int gy;
    int dist;
    int heap_index;
    bool open;
    struct Vertex *prev;
} Vertex;

int v_index(int gx, int gy);
void init_vertices(Vertex graph[NUM_VERTICES], const Maze *maze);

// Binary min-heap implementation
typedef struct {
    Vertex *arr[NUM_VERTICES];          // static array allocation - heap is contained within
    int size;                           // number of elements in heap
} MinHeap;

bool insert(MinHeap *Q, Vertex *v);
Vertex* delete_min(MinHeap *Q);

bool dijkstra(Vertex graph[NUM_VERTICES], const int sources[][2], int num_sources);