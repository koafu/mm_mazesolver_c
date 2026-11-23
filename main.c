#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "API.h"

#define MAZE_SIZE 16
#define MAX_CELL_VALUE 999 

void log(char* text) {
    fprintf(stderr, "%s\n", text);
    fflush(stderr);
}

typedef enum {
    NORTH = 0,
    EAST,
    SOUTH,
    WEST,
    NUM_DIRECTIONS
} Direction;

const char compass[NUM_DIRECTIONS] = {'n', 'e', 's', 'w'};
const int compass_dx[NUM_DIRECTIONS] = {0, 1,  0, -1};
const int compass_dy[NUM_DIRECTIONS] = {1, 0, -1,  0};

const int start_pos[2] = {0, 0};
const int goal_pos[4][2] = {
    {7, 7},
    {7, 8},
    {8, 7},
    {8, 8},
};

typedef struct {
    int x;
    int y;
    int dist;
    bool walls[4];
} Cell;

typedef struct {
    int x;
    int y;
    Direction heading;
} Mouse; 

typedef struct {
    Cell cells[MAZE_SIZE][MAZE_SIZE];
} Maze;

void init_grid_colours() {
    API_setColor(0, 0, 'G');
    API_setColor(7, 7, 'R');
    API_setColor(7, 8, 'R');
    API_setColor(8, 7, 'R');
    API_setColor(8, 8, 'R');
}

void init_mouse(Mouse *mouse) {
    mouse->x = start_pos[0];
    mouse->y = start_pos[1];
    mouse->heading = NORTH;
}

void init_maze_cells(Maze *maze) {
    memset(maze->cells, 0, sizeof(maze->cells)); // filling all members of cell objects with 0 - preforms initialisation of walls

    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            maze->cells[y][x].x = x;
            maze->cells[y][x].y = y;
            maze->cells[y][x].dist = MAX_CELL_VALUE;
        }
    }

    for (int i = 0; i < 4; i++) {
        int goal_x = goal_pos[i][0];
        int goal_y = goal_pos[i][1];
        maze->cells[goal_y][goal_x].dist = 0;
    }
}

void reset_maze_cells(Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            maze->cells[y][x].x = x;
            maze->cells[y][x].y = y;
            maze->cells[y][x].dist = MAX_CELL_VALUE;
        }
    }

    for (int i = 0; i < 4; i++) {
        int goal_x = goal_pos[i][0];
        int goal_y = goal_pos[i][1];
        maze->cells[goal_y][goal_x].dist = 0;
    }
}

void set_wall(Maze *maze, int x, int y, Direction dir) {
    int dx = compass_dx[dir];
    int dy = compass_dy[dir];

    maze->cells[y][x].walls[dir] = true;

    int neighbor_x = x + dx;
    int neighbor_y = y + dy;

    if ((neighbor_x >= 0 && neighbor_x < MAZE_SIZE) && (neighbor_y >= 0 && neighbor_y < MAZE_SIZE)) {
        int opposite = (dir + 2) % NUM_DIRECTIONS;
        maze->cells[neighbor_y][neighbor_x].walls[opposite] = true;
    }
}

void init_maze_walls(Maze *maze, Mouse *mouse) {
    // maze boundaries
    for (int y = 0; y < MAZE_SIZE; y++) {
        set_wall(maze, 0, y, WEST);
        set_wall(maze, MAZE_SIZE-1, y, EAST);
    }

    for (int x = 0; x < MAZE_SIZE; x++) {
        set_wall(maze, x, 0, SOUTH);
        set_wall(maze, x, MAZE_SIZE-1, NORTH);
    }

    // starting cell boundaries
    if (API_wallFront()) {
        set_wall(maze, mouse->x, mouse->y, mouse->heading);
    }
    if (API_wallRight()) {
        int rhs = (mouse->heading + 1) % NUM_DIRECTIONS;
        set_wall(maze, mouse->x, mouse->y, rhs);
    }
    if (API_wallLeft()) {
        int lhs = (mouse->heading + NUM_DIRECTIONS - 1) % NUM_DIRECTIONS;
        set_wall(maze, mouse->x, mouse->y, lhs);
    }
}

void update_grid_walls(Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            for (int dir = 0; dir < NUM_DIRECTIONS; dir++) {
                if (maze->cells[y][x].walls[dir] == true) {
                    API_setWall(x, y, compass[dir]);
                }
            }
        }
    }
}

void update_grid_text(Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            char text[10];
            snprintf(text, sizeof(text), "%d", maze->cells[y][x].dist);

            API_setText(x, y, text);
        }
    }
}

void flood_fill(int goal_pos[4][2], Maze *maze) {}

int main() {
    init_grid_colours();

    Mouse mouse;
    init_mouse(&mouse);

    Maze maze;
    init_maze_cells(&maze);
    init_maze_walls(&maze, &mouse);

    update_grid_walls(&maze);
    update_grid_text(&maze);

    return 0;
}