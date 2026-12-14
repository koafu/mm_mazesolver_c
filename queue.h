#pragma once

#include <stdbool.h>
#include "config.h"

typedef struct {
    int data[NUM_MAZE_CELLS][2];
    int front;
    int rear;
} Queue;

void init_queue(Queue *queue);
int is_full(Queue *queue);
int is_empty(Queue *queue);
bool enqueue(Queue *queue, const int data[2]);
bool dequeue(Queue *queue, int data[2]);
