#include <stdbool.h>

#include "config.h"
#include "maze.h"
#include "mouse.h"

int main() {
    init_grid_colours();

    Mouse mouse;
    init_mouse(&mouse);

    Maze maze;
    init_maze_cells(&maze);
    init_maze_walls(&maze);

    update_grid_walls(&maze);
    update_grid_text(&maze);

    State state = SEARCH_GOAL;
    State next_state = state;
    bool entering = true;

    int best_path = MAX_CELL_VALUE;

    while (state != DONE) {  
        switch (state) {
            case SEARCH_GOAL:
                if (entering) {
                    sense_walls(&mouse, &maze);
                    entering = false;
                }

                flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, true);
                if (!traverse(&mouse, &maze)) {
                    log_msg("Traverse failed.");
                    next_state = DONE;
                    break;
                }
                sense_walls(&mouse, &maze);

                if (is_at_goal(&mouse)) {
                    log_msg("Maze center found.");

                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    best_path = maze.cells[start_pos[1]][start_pos[0]].dist;

                    next_state = RETURN_EXPLORE;
                    break;
                }

                update_grid_text(&maze);
                update_grid_walls(&maze);
                update_grid_colours(&maze);
                break;

            case RETURN_START:
                if (entering) {
                    sense_walls(&mouse, &maze);
                    flood_fill(&start_pos, 1, &maze, false); // pessimistic return
                    update_grid_text(&maze);
                    entering = false;
                }

                if (!follow(&mouse, &maze)) {
                    log_msg("Follow failed.");
                    next_state = DONE;
                    break;
                }
                
                if (is_at_start(&mouse)) {
                    log_msg("Returned to starting cell. Starting speed run...");
                    next_state = SPEED_RUN;
                }
                break;

            case RETURN_EXPLORE:
                if (entering) {
                    sense_walls(&mouse, &maze);
                    entering = false;
                }

                bool new_cell = !maze.cells[mouse.y][mouse.x].explored;

                if (new_cell && is_maze_solved(&maze)) {
                    log_msg("Optimal path proven. Returning to start...");
                    next_state = RETURN_START;
                    break;
                }

                flood_fill(&start_pos, 1, &maze, true);
                if (!traverse(&mouse, &maze)) {
                    log_msg("Traverse failed.");
                    next_state = DONE;
                    break;
                }
                sense_walls(&mouse, &maze);

                if (is_at_start(&mouse)) {
                    log_msg("Returned to starting cell. Starting speed run...");
                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);

                    if (maze.cells[start_pos[1]][start_pos[0]].dist < best_path) {
                        best_path = maze.cells[start_pos[1]][start_pos[0]].dist;
                        log_msg("Better path found!");
                    }
                    next_state = SPEED_RUN;
                    break;
                }

                if (is_maze_covered(&maze)) {
                    log_msg("Maze coverage exceeds 95%. Returning to start");
                    next_state = RETURN_START;
                    break;
                }

                update_grid_text(&maze);
                update_grid_walls(&maze);
                update_grid_colours(&maze);
                break;

            case SPEED_RUN:
                if (entering) {
                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    update_grid_text(&maze);
                    reconstruct_path(&maze);
                    entering = false;
                }

                if (!follow(&mouse, &maze)) {
                    log_msg("Follow failed.");
                    next_state = DONE;
                    break;
                }

                if (is_at_goal(&mouse)) {
                    log_msg("Completed speed run.");
                    next_state = DONE;
                }
                break;
            
            default:
                next_state = DONE;
                break;
        }

        if (next_state != state) {
            entering = true;
            state = next_state;
        }
    }
    return 0;
}