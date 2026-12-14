#include <stdbool.h>

#include "config.h"
#include "queue.h"


void init_queue(Queue *queue) {
    queue->front = -1;
    queue->rear = -1;
}

int is_full(Queue *queue) {
    return (queue->rear + 1) % NUM_MAZE_CELLS == queue->front;
}

int is_empty(Queue *queue) {
    return queue->front == -1;
}

bool enqueue(Queue *queue, const int data[2]) {
    if (is_full(queue)) {
        log_msg("Queue Overflow");
        return false; // unsuccessful
    }

    if (queue->front == -1) queue->front = 0;

    queue->rear = (queue->rear + 1) % NUM_MAZE_CELLS;
    queue->data[queue->rear][0] = data[0];
    queue->data[queue->rear][1] = data[1];

    return true; // successful
}

bool dequeue(Queue *queue, int data[2]) {
    // data[2] argument used to retrieve coordinates
    if (is_empty(queue)) {
        log_msg("Queue Underflow");
        return false; // unsuccessful
    }

    data[0] = queue->data[queue->front][0];
    data[1] = queue->data[queue->front][1];

    if (queue->front == queue->rear) {
        queue->front = queue->rear = -1;
    } else {
        queue->front = (queue->front + 1) % NUM_MAZE_CELLS;
    }

    return true; // successful
}
