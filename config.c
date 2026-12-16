#include <stdio.h>

#include "config.h"

const char compass[NUM_DIRECTIONS] = {'n', 'e', 's', 'w'};
const int compass_dx[NUM_DIRECTIONS] = {0, 1,  0, -1};
const int compass_dy[NUM_DIRECTIONS] = {1, 0, -1,  0};

const int start_pos[2] = {0, 0};
const int goal_pos[NUM_GOAL_CELLS][2] = {
    {7, 7},
    {7, 8},
    {8, 7},
    {8, 8},
};

void log_msg(char *text) {
    fprintf(stderr, "%s\n", text);
    fflush(stderr);
}