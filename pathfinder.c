#include <stdlib.h>
#include <stdbool.h>

#include "pathfinder.h"

int v_index(int x, int y) {
    return (y * MAZE_SIZE + x);
}

void init_vertices(Vertex graph[NUM_MAZE_CELLS]) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            Vertex *v = &graph[v_index(x, y)];
            v->x = x;
            v->y = y;
            v->dist = MAX_CELL_VALUE;
            v->prev = NULL;
            for (int i = 0; i < NUM_DIRECTIONS_EXT; i++) {
                v->edges[i] = MAX_EDGE_COST;
            }
        }
    }
}

void heap_swap(MinHeap *Q, int i, int j) {
    Vertex *temp;

    temp = Q->arr[i];
    Q->arr[i] = Q->arr[j];
    Q->arr[j] = temp;
}

int left(int i) {
    return (2 * i + 1);
}

int right(int i) {
    return (2 * i + 2);
}

int parent(int i) {
    return (i - 1) / 2; // integer division
}

bool is_leaf(MinHeap *Q, int i) {
    return left(i) >= Q->size;
}

bool insert_last(MinHeap *Q, Vertex *v) {
    if (Q->size == MIN_HEAP_CAPACITY) {
        return false;
    }
    Q->arr[Q->size] = v;
    Q->size++;

    return true;
}

void min_heapify_up(MinHeap *Q, int i) {
    if (i == 0) {
        return;
    }

    if (Q->arr[parent(i)]->dist > Q->arr[i]->dist) {
        heap_swap(Q, parent(i), i);
        min_heapify_up(Q, parent(i));
    } else {
        return;
    }
}

bool insert(MinHeap *Q, Vertex *v) {
    if (!insert_last(Q, v)) {
        return false;
    }
    min_heapify_up(Q, Q->size - 1);
    return true;
}

Vertex* delete_last(MinHeap *Q) {
    Q->size--;
    return Q->arr[Q->size];
}

void min_heapify_down(MinHeap *Q, int i) {
    if (is_leaf(Q, i)) {
        return;
    }

    bool left_min;

    if (right(i) >= Q->size) {
        left_min = true;        
    } else {
        left_min = Q->arr[left(i)]->dist <= Q->arr[right(i)]->dist;
    }

    int min_child = left_min ? left(i) : right(i);

    if (Q->arr[i]->dist > Q->arr[min_child]->dist) {
        heap_swap(Q, i, min_child);
        min_heapify_down(Q, min_child);
    }
}

Vertex* delete_min(MinHeap *Q) {
    if (Q->size == 0) {
        return NULL;
    }

    heap_swap(Q, 0, Q->size - 1);
    Vertex *v = delete_last(Q);
    min_heapify_down(Q, 0);

    return v;
}