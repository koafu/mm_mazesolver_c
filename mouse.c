#include "API.h"
#include "config.h"
#include "mouse.h"

void init_mouse(Mouse *mouse) {
    mouse->x = start_pos[0];
    mouse->y = start_pos[1];
    mouse->heading = NORTH;
}

bool sense_walls(Mouse *mouse, Maze *maze) {
    // return true if sensed a new cell
    Cell *mouse_cell = &maze->cells[mouse->y][mouse->x];
    if (mouse_cell->explored) {
        return false;
    }

    Direction front = mouse->heading;
    Direction right = (mouse->heading + 1) % NUM_DIRECTIONS;
    Direction left  = (mouse->heading + NUM_DIRECTIONS - 1) % NUM_DIRECTIONS;

    set_wall(maze, mouse->x, mouse->y, front, API_wallFront() ? WALL : NOWALL);
    set_wall(maze, mouse->x, mouse->y, right, API_wallRight() ? WALL : NOWALL);
    set_wall(maze, mouse->x, mouse->y, left,  API_wallLeft()  ? WALL : NOWALL);

    mouse_cell->explored = true;
    maze->coverage++;
    return true;
}

bool is_at_goal(Mouse *mouse) {
    for (int i = 0; i < NUM_GOAL_CELLS; i++) {
        if (mouse->x == goal_pos[i][0] && mouse->y == goal_pos[i][1]) {
            return true;
        }
    }
    return false;
}

bool is_at_start(Mouse *mouse) {
    if (mouse->x == start_pos[0] && mouse->y == start_pos[1]) {
        return true;
    }
    return false;
}

int select_exit(const int exit_dist[], const bool explored[], const Mouse *mouse) {
    // return index of optimal exit in exit_dist[]
    // favor unexplored neighbors
    // favor exit aligned with mouse heading
    int min = exit_dist[0];
    int optimal = 0;

    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        if (exit_dist[i] < min) {
            min = exit_dist[i];
            optimal = i;
        } else if (exit_dist[i] == min) {
            if (!explored[i] && explored[optimal]) {
                optimal = i;
            } else if (explored[i] == explored[optimal] && mouse->heading == i) {
                optimal = i;
            }
        }
    }
    return optimal;
}

bool traverse(Mouse *mouse, Maze *maze) {
    // return true if traverse successful
    Cell *curr_cell = &maze->cells[mouse->y][mouse->x];

    bool explored_exits[NUM_DIRECTIONS] = {false};      // explored neighbors (n,e,s,w)
    bool available_exits[NUM_DIRECTIONS]  = {false};    // available exits 
    int exit_distances[NUM_DIRECTIONS]  = {             // exit distances
        MAX_CELL_VALUE,
        MAX_CELL_VALUE,
        MAX_CELL_VALUE,
        MAX_CELL_VALUE
    }; 

    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        if (!curr_cell->walls[i] || curr_cell->walls[i] == VIRTUAL) {
            Cell *curr_exit = &maze->cells[curr_cell->y + compass_dy[i]][curr_cell->x + compass_dx[i]];
            explored_exits[i] = curr_exit->explored;
            available_exits[i] = true;
            exit_distances[i] = curr_exit->dist;
        }
    }

    bool all_false = true;
    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        if (available_exits[i]) {
            all_false = false;
            break;
        }
    }

    if (all_false) {
        log_msg("Mouse stuck!");
        return false;
    }

    int target = select_exit(exit_distances, explored_exits, mouse);
    if (exit_distances[target] >= curr_cell->dist) {
        log_msg("Mouse target greater than current!");
        return false;
    }

    int heading_error = (target - mouse->heading + NUM_DIRECTIONS) % NUM_DIRECTIONS;
    if (heading_error == 1) {
        API_turnRight();
    } else if (heading_error == 3) {
        API_turnLeft();
    } else if (heading_error == 2) {
        API_turnRight();
        API_turnRight();
    }
    API_moveForward();
    
    mouse->heading = target;
    mouse->x = mouse->x + compass_dx[target];
    mouse->y = mouse->y + compass_dy[target];

    return true;
}

bool follow(Mouse *mouse, const Maze *maze) {
    // follow descending grid values
    // return true if successful
    const Cell *curr_cell = &maze->cells[mouse->y][mouse->x];
    int target;
    bool valid_next = false;

    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        if (curr_cell->walls[i] == NOWALL) {
            int neighbor_x = curr_cell->x + compass_dx[i];
            int neighbor_y = curr_cell->y + compass_dy[i];

            if (maze->cells[neighbor_y][neighbor_x].dist == curr_cell->dist - 1) {
                curr_cell = &maze->cells[neighbor_y][neighbor_x];
                target = i;
                valid_next = true;
                break;
            }
        }
    }

    if (!valid_next) {
        log_msg("Error in grid distances - no valid target.");
        return false;
    }

    int heading_error = (target - mouse->heading + NUM_DIRECTIONS) % NUM_DIRECTIONS;
    if (heading_error == 1) {
        API_turnRight();
    } else if (heading_error == 3) {
        API_turnLeft();
    } else if (heading_error == 2) {
        API_turnRight();
        API_turnRight();
    }
    API_moveForward();
    
    mouse->heading = target;
    mouse->x = mouse->x + compass_dx[target];
    mouse->y = mouse->y + compass_dy[target];

    return true;
}

bool graph_traverse(Mouse *mouse, const Vertex graph[NUM_VERTICES]) {
    ;
}