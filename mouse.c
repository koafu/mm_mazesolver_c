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
    mouse->heading8 = dir4_to_dir8(mouse->heading);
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

static void turn_to_dir8(Mouse *mouse, Dir8 target) {
    int diff = (target - mouse->heading8 + NUM_DIRECTIONS_EXT) % NUM_DIRECTIONS_EXT;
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
    mouse->heading8 = target;
}

bool graph_traverse(Mouse *mouse, const Vertex graph[NUM_VERTICES],
                    const int targets[][2], int num_targets) {
    // 1. Cell center -> best adjacent edge midpoint (half-step)
    if (mouse->gx % 2 == 0 && mouse->gy % 2 == 0) {
        const Vertex *best = NULL;
        Dir8 best_dir = DIR8_N;

        for (int d = 0; d < NUM_DIRECTIONS; d++) {
            int idx = v_index(mouse->gx + compass_dx[d], mouse->gy + compass_dy[d]);
            if (idx < 0) continue;

            const Vertex *v = &graph[idx];
            if (!v->open || v->dist >= MAX_DIST) continue;

            Dir8 dir8 = dir4_to_dir8((Direction)d);
            if (!best || v->dist < best->dist ||
                (v->dist == best->dist &&
                 dir8_turn_steps(mouse->heading8, dir8) < dir8_turn_steps(mouse->heading8, best_dir))) {
                best = v;
                best_dir = dir8;
            }
        }
        if (!best) {
            log_msg("No reachable edge from cell center.");
            return false;
        }

        turn_to_dir8(mouse, best_dir);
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

        Dir8 next_dir = NUM_DIRECTIONS_EXT;
        for (int d = 0; d < NUM_DIRECTIONS_EXT; d++) {
            if (DX8[d] == sx && DY8[d] == sy) {
                next_dir = (Dir8)d;
                break;
            }
        }
        if (next_dir == NUM_DIRECTIONS_EXT) {
            log_msg("Invalid edge transition.");
            return false;
        }

        turn_to_dir8(mouse, next_dir);
        int ok = dir8_is_diagonal(next_dir) ? API_moveForwardHalf() : API_moveForward();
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
    Dir8 cand_dirs[2] = { is_vertical ? DIR8_W : DIR8_S, is_vertical ? DIR8_E : DIR8_N };
    int best_tx = -1, best_ty = -1;
    Dir8 exit_dir = NUM_DIRECTIONS_EXT;

    for (int c = 0; c < 2; c++) {
        int tx = (curr->gx + DX8[cand_dirs[c]]) / 2;
        int ty = (curr->gy + DY8[cand_dirs[c]]) / 2;
        for (int t = 0; t < num_targets; t++) {
            if (tx == targets[t][0] && ty == targets[t][1]) {
                if (exit_dir == NUM_DIRECTIONS_EXT ||
                    dir8_turn_steps(mouse->heading8, cand_dirs[c]) < dir8_turn_steps(mouse->heading8, exit_dir)) {
                    best_tx = tx;
                    best_ty = ty;
                    exit_dir = cand_dirs[c];
                }
                break;
            }
        }
    }
    if (exit_dir == NUM_DIRECTIONS_EXT) {
        log_msg("Terminal edge has no adjacent target cell.");
        return false;
    }

    turn_to_dir8(mouse, exit_dir);
    if (!API_moveForwardHalf()) {
        log_msg("Crash on half-step exit.");
        return false;
    }
    mouse->gx = 2 * best_tx;
    mouse->gy = 2 * best_ty;
    mouse->x = best_tx;
    mouse->y = best_ty;
    mouse->heading = (Direction)(exit_dir / 2);
    return true;
}