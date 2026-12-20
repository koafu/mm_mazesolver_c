#include <stdlib.h>
#include <stdbool.h>

#include "speedsolver.h"
#include "mazesolver.h"

int v_index(int gx, int gy) {
    const int max_g = 2 * (MAZE_SIZE - 1);
    if (gx < 0 || gx > max_g || gy < 0 || gy > max_g || (gx + gy) % 2 == 0) {
        return -1;
    }
    if (gx % 2 != 0) {
        // Vertical edge: gx is odd (1..29), gy is even (0..30)
        return (gy / 2) * (MAZE_SIZE - 1) + (gx / 2);
    } else {
        // Horizontal edge: gx is even (0..30), gy is odd (1..29)
        return NUM_VERT_EDGES + (gy / 2) * MAZE_SIZE + (gx / 2);
    }
}

void init_vertices(Vertex graph[NUM_STATES], const Maze *maze) {
    // 1. Vertical internal edges (East wall of each cell, excluding right border)
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE - 1; x++) {
            int gx = 2 * x + 1;
            int gy = 2 * y;
            int edge_idx = v_index(gx, gy);
            bool is_open = (maze->cells[y][x].walls[EAST / 2] == NOWALL);

            for (int d = 0; d < NUM_DIRECTIONS; d++) {
                Vertex *v = &graph[s_index(edge_idx, (Direction)d)];
                v->gx = gx;
                v->gy = gy;
                v->dir = (Direction)d;
                v->dist = MAX_DIST;
                v->heap_index = -1;
                v->open = is_open;
                v->prev = NULL;
            }
        }
    }

    // 2. Horizontal internal edges (North wall of each cell, excluding top border)
    for (int y = 0; y < MAZE_SIZE - 1; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            int gx = 2 * x;
            int gy = 2 * y + 1;
            int edge_idx = v_index(gx, gy);
            bool is_open = (maze->cells[y][x].walls[NORTH / 2] == NOWALL);

            for (int d = 0; d < NUM_DIRECTIONS; d++) {
                Vertex *v = &graph[s_index(edge_idx, (Direction)d)];
                v->gx = gx;
                v->gy = gy;
                v->dir = (Direction)d;
                v->dist = MAX_DIST;
                v->heap_index = -1;
                v->open = is_open;
                v->prev = NULL;
            }
        }
    }
}

static void heap_swap(MinHeap *Q, int i, int j) {
    Vertex *temp = Q->arr[i];
    Q->arr[i] = Q->arr[j];
    Q->arr[j] = temp;

    Q->arr[i]->heap_index = i;
    Q->arr[j]->heap_index = j;
}

static int left(int i) {
    return (2 * i + 1);
}

static int right(int i) {
    return (2 * i + 2);
}

static int parent(int i) {
    return (i - 1) / 2; // integer division
}

static bool is_leaf(MinHeap *Q, int i) {
    return left(i) >= Q->size;
}

static bool insert_last(MinHeap *Q, Vertex *v) {
    if (Q->size == NUM_STATES) {
        return false;
    }
    Q->arr[Q->size] = v;
    Q->arr[Q->size]->heap_index = Q->size;
    Q->size++;

    return true;
}

static void min_heapify_up(MinHeap *Q, int i) {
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
    if (v->heap_index != -1 || !insert_last(Q, v)) {
        return false;
    }
    min_heapify_up(Q, Q->size - 1);
    return true;
}

static Vertex* delete_last(MinHeap *Q) {
    Q->size--;
    Q->arr[Q->size]->heap_index = -1;
    return Q->arr[Q->size];
}

static void min_heapify_down(MinHeap *Q, int i) {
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

bool dijkstra(Vertex graph[NUM_STATES], const int sources[][2], int num_sources) {
    for (int i = 0; i < NUM_STATES; i++) {
        graph[i].dist = MAX_DIST;
        graph[i].heap_index = -1;
        graph[i].prev = NULL;
    }

    MinHeap Q;
    Q.size = 0;

    for (int t = 0; t < num_sources; t++) {
        if (sources[t][0] < 0 || sources[t][0] >= MAZE_SIZE ||
            sources[t][1] < 0 || sources[t][1] >= MAZE_SIZE) {
            continue;
        }
        int cx = 2 * sources[t][0];
        int cy = 2 * sources[t][1];

        for (int d = 0; d < NUM_DIRECTIONS; d += 2) {
            int idx = v_index(cx + compass_dx[d], cy + compass_dy[d]);
            if (idx < 0) {
                continue;
            }

            Vertex *v = &graph[s_index(idx, (Direction)d)];
            if (!v->open || v->heap_index != -1) {
                continue;
            }

            v->dist = HALF_CELL_COST;
            v->prev = NULL;
            if (!insert(&Q, v)) {
                log_msg("Failed to initialize priority queue.");
                return false;
            }
        }
    }

    if (Q.size == 0) {
        log_msg("Target cells have no open entrances.");
        return false;
    }

    while (Q.size != 0) {
        Vertex *u = delete_min(&Q);
        if (u == NULL) {
            return false;
        }

        bool is_vertical = (u->gx % 2 != 0);

        for (int d = 0; d < NUM_DIRECTIONS; d++) {
            /*  Only continue forward across edge u into the next cell
                (also excludes perpendicular cardinal moves, 135/180-degree
                reversals, and same-cell 90-degree bounces). */
            if (is_vertical && compass_dx[d] != compass_dx[u->dir]) continue;
            if (!is_vertical && compass_dy[d] != compass_dy[u->dir]) continue;

            bool is_diag = dir_is_diagonal((Direction)d);
            int step = is_diag ? 1 : 2;
            int idx = v_index(u->gx + compass_dx[d] * step, u->gy + compass_dy[d] * step);
            if (idx < 0) {
                continue;
            }

            Vertex *v = &graph[s_index(idx, (Direction)d)];
            if (!v->open) {
                continue;
            }

            int v_penalty = turn_penalty(dir_turn_steps(u->dir, (Direction)d));
            if (v_penalty >= MAX_DIST) {
                continue;
            }

            int alt = u->dist + (is_diag ? DIAG_COST : STRAIGHT_COST) + v_penalty;

            if (alt < v->dist) {
                v->prev = u;
                v->dist = alt;
                if (v->heap_index == -1) {
                    if (!insert(&Q, v)) {
                        log_msg("Priority queue overflow.");
                        return false;
                    }
                } else {
                    min_heapify_up(&Q, v->heap_index);
                }
            }
        }
    }

    return true;
}