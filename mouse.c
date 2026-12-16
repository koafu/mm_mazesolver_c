#include <stddef.h>

#include "API.h"
#include "config.h"
#include "mouse.h"

void init_mouse(Mouse *mouse) {
    mouse->x = start_pos[0];
    mouse->y = start_pos[1];
    mouse->heading = NORTH;
    mouse->gx = 2 * mouse->x;
    mouse->gy = 2 * mouse->y;
}

bool sense_walls(Mouse *mouse, Maze *maze) {
    // return true if sensed a new cell
    Cell *mouse_cell = &maze->cells[mouse->y][mouse->x];
    if (mouse_cell->explored) {
        return false;
    }

    Direction front = mouse->heading;
    Direction right = (mouse->heading + 2) % NUM_DIRECTIONS;
    Direction left  = (mouse->heading + NUM_DIRECTIONS - 2) % NUM_DIRECTIONS;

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

Direction select_exit(const int exit_dist[], const bool explored[], const Mouse *mouse) {
    // return optimal cardinal Direction from exit_dist[]
    // favor unexplored neighbors
    // favor exit aligned with mouse heading
    int min = exit_dist[0];
    int optimal = 0;

    for (int i = 0; i < NUM_CARDINALS; i++) {
        if (exit_dist[i] < min) {
            min = exit_dist[i];
            optimal = i;
        } else if (exit_dist[i] == min) {
            if (!explored[i] && explored[optimal]) {
                optimal = i;
            } else if (explored[i] == explored[optimal] && mouse->heading == (Direction)(i * 2)) {
                optimal = i;
            }
        }
    }
    return (Direction)(optimal * 2);
}

bool traverse(Mouse *mouse, Maze *maze) {
    // return true if traverse successful
    Cell *curr_cell = &maze->cells[mouse->y][mouse->x];

    bool explored_exits[NUM_CARDINALS] = {false};      // explored neighbors (n,e,s,w)
    bool available_exits[NUM_CARDINALS] = {false};     // available exits 
    int exit_distances[NUM_CARDINALS] = {              // exit distances
        MAX_CELL_VALUE,
        MAX_CELL_VALUE,
        MAX_CELL_VALUE,
        MAX_CELL_VALUE
    }; 

    for (int i = 0; i < NUM_DIRECTIONS; i += 2) {
        if (!curr_cell->walls[i / 2] || curr_cell->walls[i / 2] == VIRTUAL) {
            Cell *curr_exit = &maze->cells[curr_cell->y + compass_dy[i]][curr_cell->x + compass_dx[i]];
            explored_exits[i / 2] = curr_exit->explored;
            available_exits[i / 2] = true;
            exit_distances[i / 2] = curr_exit->dist;
        }
    }

    bool all_false = true;
    for (int i = 0; i < NUM_CARDINALS; i++) {
        if (available_exits[i]) {
            all_false = false;
            break;
        }
    }

    if (all_false) {
        log_msg("Mouse stuck!");
        return false;
    }

    Direction target = select_exit(exit_distances, explored_exits, mouse);
    if (exit_distances[target / 2] >= curr_cell->dist) {
        log_msg("Mouse target greater than current!");
        return false;
    }

    int heading_error = (target - mouse->heading + NUM_DIRECTIONS) % NUM_DIRECTIONS;
    if (heading_error == 2) {
        API_turnRight();
    } else if (heading_error == 6) {
        API_turnLeft();
    } else if (heading_error == 4) {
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
    Direction target = NORTH;
    bool valid_next = false;

    for (int i = 0; i < NUM_DIRECTIONS; i += 2) {
        if (curr_cell->walls[i / 2] == NOWALL) {
            int neighbor_x = curr_cell->x + compass_dx[i];
            int neighbor_y = curr_cell->y + compass_dy[i];

            if (maze->cells[neighbor_y][neighbor_x].dist == curr_cell->dist - 1) {
                curr_cell = &maze->cells[neighbor_y][neighbor_x];
                target = (Direction)i;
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
    if (heading_error == 2) {
        API_turnRight();
    } else if (heading_error == 6) {
        API_turnLeft();
    } else if (heading_error == 4) {
        API_turnRight();
        API_turnRight();
    }
    API_moveForward();
    
    mouse->heading = target;
    mouse->x = mouse->x + compass_dx[target];
    mouse->y = mouse->y + compass_dy[target];

    return true;
}

static void turn_to_dir(Mouse *mouse, Direction target) {
    int diff = (target - mouse->heading + NUM_DIRECTIONS) % NUM_DIRECTIONS;
    switch (diff) {
        case 1: API_turnRight45(); break;
        case 2: API_turnRight(); break;
        case 3: API_turnRight(); API_turnRight45(); break;
        case 4: API_turnRight(); API_turnRight(); break;
        case 5: API_turnLeft(); API_turnLeft45(); break;
        case 6: API_turnLeft(); break;
        case 7: API_turnLeft45(); break;
        default: break;
    }
    mouse->heading = target;
}

bool graph_traverse(Mouse *mouse, const Vertex graph[NUM_VERTICES],
                    const int targets[][2], int num_targets) {
    // 1. Cell center -> best adjacent edge midpoint (half-step)
    if (mouse->gx % 2 == 0 && mouse->gy % 2 == 0) {
        const Vertex *best = NULL;
        Direction best_dir = NORTH;

        for (int d = 0; d < NUM_DIRECTIONS; d += 2) {
            int idx = v_index(mouse->gx + compass_dx[d], mouse->gy + compass_dy[d]);
            if (idx < 0) continue;

            const Vertex *v = &graph[idx];
            if (!v->open || v->dist >= MAX_DIST) continue;

            Direction dir = (Direction)d;
            if (!best || v->dist < best->dist ||
                (v->dist == best->dist &&
                 dir_turn_steps(mouse->heading, dir) < dir_turn_steps(mouse->heading, best_dir))) {
                best = v;
                best_dir = dir;
            }
        }
        if (!best) {
            log_msg("No reachable edge from cell center.");
            return false;
        }

        turn_to_dir(mouse, best_dir);
        if (!API_moveForwardHalf()) {
            log_msg("Crash on half-step entry.");
            return false;
        }
        mouse->gx = best->gx;
        mouse->gy = best->gy;
        return true;
    }

    int idx = v_index(mouse->gx, mouse->gy);
    if (idx < 0) {
        log_msg("Mouse off valid graph edge.");
        return false;
    }
    const Vertex *curr = &graph[idx];

    // 2. Edge midpoint -> next edge midpoint (full step straight, half step diagonal)
    if (curr->prev != NULL) {
        int dx = curr->prev->gx - curr->gx;
        int dy = curr->prev->gy - curr->gy;
        int sx = (dx > 0) - (dx < 0);
        int sy = (dy > 0) - (dy < 0);

        Direction next_dir = NUM_DIRECTIONS;
        for (int d = 0; d < NUM_DIRECTIONS; d++) {
            if (compass_dx[d] == sx && compass_dy[d] == sy) {
                next_dir = (Direction)d;
                break;
            }
        }
        if (next_dir == NUM_DIRECTIONS) {
            log_msg("Invalid edge transition.");
            return false;
        }

        turn_to_dir(mouse, next_dir);
        int ok = dir_is_diagonal(next_dir) ? API_moveForwardHalf() : API_moveForward();
        if (!ok) {
            log_msg("Crash on edge traversal.");
            return false;
        }
        mouse->gx = curr->prev->gx;
        mouse->gy = curr->prev->gy;
        return true;
    }

    // 3. Terminal edge midpoint -> target cell center (half-step + cell sync)
    bool is_vertical = (curr->gx % 2 != 0);
    Direction cand_dirs[2] = { is_vertical ? WEST : SOUTH, is_vertical ? EAST : NORTH };
    int best_tx = -1, best_ty = -1;
    Direction exit_dir = NUM_DIRECTIONS;

    for (int c = 0; c < 2; c++) {
        int tx = (curr->gx + compass_dx[cand_dirs[c]]) / 2;
        int ty = (curr->gy + compass_dy[cand_dirs[c]]) / 2;
        for (int t = 0; t < num_targets; t++) {
            if (tx == targets[t][0] && ty == targets[t][1]) {
                if (exit_dir == NUM_DIRECTIONS ||
                    dir_turn_steps(mouse->heading, cand_dirs[c]) < dir_turn_steps(mouse->heading, exit_dir)) {
                    best_tx = tx;
                    best_ty = ty;
                    exit_dir = cand_dirs[c];
                }
                break;
            }
        }
    }
    if (exit_dir == NUM_DIRECTIONS) {
        log_msg("Terminal edge has no adjacent target cell.");
        return false;
    }

    turn_to_dir(mouse, exit_dir);
    if (!API_moveForwardHalf()) {
        log_msg("Crash on half-step exit.");
        return false;
    }
    mouse->gx = 2 * best_tx;
    mouse->gy = 2 * best_ty;
    mouse->x = best_tx;
    mouse->y = best_ty;
    return true;
}