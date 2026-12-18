#include <stdio.h>
#include <string.h>

#include "API.h"
#include "config.h"
#include "mazesolver.h"
#include "queue.h"

void init_grid_colours() {
    API_setColor(0, 0, 'G');
    API_setColor(7, 7, 'R');
    API_setColor(7, 8, 'R');
    API_setColor(8, 7, 'R');
    API_setColor(8, 8, 'R');
}

void init_maze_cells(Maze *maze) {
    memset(maze, 0, sizeof(*maze));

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

void reset_maze_cells(const int targets[][2], int num_targets, Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            maze->cells[y][x].dist = MAX_CELL_VALUE;
        }
    }

    for (int i = 0; i < num_targets; i++) {
        int target_x = targets[i][0];
        int target_y = targets[i][1];
        maze->cells[target_y][target_x].dist = 0;
    }
}

void set_wall(Maze *maze, int x, int y, Direction dir, WallType type) {
    int dx = compass_dx[dir];
    int dy = compass_dy[dir];

    maze->cells[y][x].walls[dir / 2] = type;

    int neighbor_x = x + dx;
    int neighbor_y = y + dy;

    if ((neighbor_x >= 0 && neighbor_x < MAZE_SIZE) && (neighbor_y >= 0 && neighbor_y < MAZE_SIZE)) {
        int opposite = (dir + 4) % NUM_DIRECTIONS;
        maze->cells[neighbor_y][neighbor_x].walls[opposite / 2] = type;
    }
}

void init_maze_walls(Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            for (int i = 0; i < NUM_CARDINALS; i++) {
                maze->cells[y][x].walls[i] = VIRTUAL; 
            }
        }
    }

    // maze boundaries
    for (int y = 0; y < MAZE_SIZE; y++) {
        set_wall(maze, 0, y, WEST, WALL);
        set_wall(maze, MAZE_SIZE-1, y, EAST, WALL);
    }

    for (int x = 0; x < MAZE_SIZE; x++) {
        set_wall(maze, x, 0, SOUTH, WALL);
        set_wall(maze, x, MAZE_SIZE-1, NORTH, WALL);
    }
}

void update_grid_walls(Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            for (int dir = 0; dir < NUM_DIRECTIONS; dir += 2) {
                if (maze->cells[y][x].walls[dir / 2] == WALL) {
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

void update_grid_colours(Maze *maze) {
    for (int y = 0; y < MAZE_SIZE; y++) {
        for (int x = 0; x < MAZE_SIZE; x++) {
            if (maze->cells[y][x].explored) {
                API_setColor(x, y, 'A');
            }
        }
    }
}

void flood_fill(const int targets[][2], int num_targets, Maze *maze, bool opt) {
    // opt: optimistic flood-fill ie ignore virtual walls

    reset_maze_cells(targets, num_targets, maze);

    Queue q;
    init_queue(&q);

    for (int i = 0; i < num_targets; i++) {
        enqueue(&q, targets[i]);
    }

    while (!is_empty(&q)) {
        int current[2];
        dequeue(&q, current);

        int curr_x = current[0];
        int curr_y = current[1];

        int new_dist = maze->cells[curr_y][curr_x].dist + 1;

        for (int i = 0; i < NUM_DIRECTIONS; i += 2) {
            WallType w = maze->cells[curr_y][curr_x].walls[i / 2];
            if (!w || (opt && w == VIRTUAL)) {
                int next_x = curr_x + compass_dx[i];
                int next_y = curr_y + compass_dy[i];

                if (next_x < 0 || next_x > MAZE_SIZE - 1) {
                    continue;
                }
                if (next_y < 0 || next_y > MAZE_SIZE - 1) {
                    continue;
                }

                if (maze->cells[next_y][next_x].dist > new_dist) {
                    maze->cells[next_y][next_x].dist = new_dist;
                    int next[2] = {next_x, next_y};
                    enqueue(&q, next);
                }
            }
        }
    }
}

bool is_maze_solved(Maze *maze) {
    int optimistic, pessimistic;

    flood_fill(goal_pos, NUM_GOAL_CELLS, maze, true);
    optimistic = maze->cells[start_pos[1]][start_pos[0]].dist;
    flood_fill(goal_pos, NUM_GOAL_CELLS, maze, false);
    pessimistic = maze->cells[start_pos[1]][start_pos[0]].dist;

    return optimistic < MAX_CELL_VALUE && optimistic == pessimistic;
}

bool is_maze_covered(Maze *maze) {
    return maze->coverage * 100 > COVERAGE_THRESHOLD_PCT * NUM_MAZE_CELLS;
}

void reconstruct_path(const Maze *maze) {
    bool path_complete = false;

    const Cell *curr_cell = &maze->cells[start_pos[1]][start_pos[0]];
    while (!path_complete) {

        API_setColor(curr_cell->x, curr_cell->y, 'B');

        for (int i = 0; i < NUM_DIRECTIONS; i += 2) {
            if (curr_cell->walls[i / 2] == NOWALL) {
                int neighbor_x = curr_cell->x + compass_dx[i];
                int neighbor_y = curr_cell->y + compass_dy[i];

                if (maze->cells[neighbor_y][neighbor_x].dist == curr_cell->dist - 1) {
                    curr_cell = &maze->cells[neighbor_y][neighbor_x];
                    break;
                }
            }
        } 

        for (int i = 0; i < NUM_GOAL_CELLS; i++) {
            if (curr_cell->x == goal_pos[i][0] && curr_cell->y == goal_pos[i][1]) {
                API_setColor(curr_cell->x, curr_cell->y, 'B');
                log_msg("Path constructed.");
                path_complete = true;
            }
        }
    }
}
