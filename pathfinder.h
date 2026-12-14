#pragma once

#include "config.h"

typedef struct Vertex Vertex;

struct Vertex {
    int x;
    int y;
    int dist;                       // vertex weighted distance
    Vertex *prev;
    int edges[NUM_DIRECTIONS_EXT];  // edge costs
};

void init_vertices(Vertex graph[NUM_MAZE_CELLS]);

// Binary min-heap implementation
typedef struct {
    Vertex *arr[MIN_HEAP_CAPACITY];     // static array allocation - heap is contained within
    int size;                           // number of elements in heap
} MinHeap;

// int left(int i);
// int right(int i);
// int parent(int i);

bool insert(MinHeap *Q, Vertex *v);

Vertex* delete_min(MinHeap *Q);

// void min_heapify_up(MinHeap *Q, int i);             // loop until heap satisfies min condition
// void min_heapify_down(int i);           // loop until heap satisfies min condition