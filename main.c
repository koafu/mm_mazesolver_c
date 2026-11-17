#include <stdio.h>
#include <stdbool.h>

#include "API.h"

#define MAZE_SIZE 16
#define MAX_CELL_VALUE 999 

typedef struct {
    int x;
    int y;
    int dist;
    bool walls[4];
} Cell;

typedef struct {
    int x;
    int y;
    int heading;
} Mouse; 