#pragma once

#include "config.h"
#include "maze.h"

#define NUM_VERT_EDGES   (MAZE_SIZE * (MAZE_SIZE - 1))          // 240
#define NUM_HORIZ_EDGES  ((MAZE_SIZE - 1) * MAZE_SIZE)          // 240
#define NUM_VERTICES     (NUM_VERT_EDGES + NUM_HORIZ_EDGES)     // 480

#define HALF_CELL_COST 5
#define DIAG_COST 7
#define STRAIGHT_COST 10

typedef enum {
    DIR8_N = 0,
    DIR8_NE,
    DIR8_E,
    DIR8_SE,
    DIR8_S,
    DIR8_SW,
    DIR8_W,
    DIR8_NW,
    NUM_DIRECTIONS_EXT
} Dir8;

// Index directly with Dir8
static const int DX8[NUM_DIRECTIONS_EXT] = { 0,  1,  1,  1,  0, -1, -1, -1 };
static const int DY8[NUM_DIRECTIONS_EXT] = { 1,  1,  0, -1, -1, -1,  0,  1 };

// Convert 4-dir to 8-dir (and back for orthogonal directions)
static inline Dir8 dir4_to_dir8(Direction d) {
    return (Dir8)(d * 2);
}

static inline bool dir8_is_diagonal(Dir8 d) {
    return (d & 1) != 0; // odd = NE, SE, SW, NW; even = N, E, S, W
}

// Opposite direction (180 degrees)
static inline Dir8 dir8_opposite(Dir8 d) {
    return (Dir8)((d + 4) % NUM_DIRECTIONS_EXT);
}

// Smallest turn between two headings, in 45-degree increments (0 = straight, 1 = 45°, 2 = 90°, 4 = 180°)
static inline int dir8_turn_steps(Dir8 from, Dir8 to) {
    int diff = (to - from + NUM_DIRECTIONS_EXT) % NUM_DIRECTIONS_EXT;
    return (diff > 4) ? (NUM_DIRECTIONS_EXT - diff) : diff;
}

typedef struct Vertex Vertex;

typedef struct Vertex {
    int gx;
    int gy;
    int dist;
    int heap_index;
    bool open;
    struct Vertex *prev;
} Vertex;

void init_vertices(Vertex graph[NUM_VERTICES], const Maze *maze);

// Binary min-heap implementation
typedef struct {
    Vertex *arr[NUM_VERTICES];          // static array allocation - heap is contained within
    int size;                           // number of elements in heap
} MinHeap;

bool insert(MinHeap *Q, Vertex *v);
Vertex* delete_min(MinHeap *Q);

bool dijkstra(Vertex graph[NUM_VERTICES], const int sources[][2], int num_sources);