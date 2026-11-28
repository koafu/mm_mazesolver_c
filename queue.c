#include <limits.h>

#define MAX_SIZE 256

typedef struct {
    int data[MAX_SIZE];
    int front;
    int rear;
} Queue;


