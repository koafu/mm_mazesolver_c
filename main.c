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
    int best_path = MAX_CELL_VALUE;

    while (state != DONE) {  
        switch (state) {
            case SEARCH_GOAL:
                sense_walls(&mouse, &maze);
                flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, true);

                if (!traverse(&mouse, &maze)) {
                    log_msg("Traverse failed.");
                    state = DONE;
                    break;
                }

                if (is_at_goal(&mouse)) {
                    sense_walls(&mouse, &maze);
                    log_msg("Maze center found.");

                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    best_path = maze.cells[start_pos[1]][start_pos[0]].dist;

                    state = RETURN_EXPLORE;
                }

                update_grid_text(&maze);
                update_grid_walls(&maze);
                update_grid_colours(&maze);
                break;

            case RETURN_START:
                if (!follow(&mouse, &maze)) {
                    log_msg("Follow failed.");
                    state = DONE;
                    break;
                }
                
                if (is_at_start(&mouse)) {
                    log_msg("Returned to starting cell.");

                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    update_grid_text(&maze);
                    reconstruct_path(&maze);
                    state = SPEED_RUN;
                }
                break;

            case RETURN_EXPLORE:
                bool new_cell = !maze.cells[mouse.y][mouse.x].explored;
                sense_walls(&mouse, &maze);

                if (new_cell && is_maze_solved(&maze)) {
                    log_msg("Optimal path proven. Returning to start...");
                    flood_fill(&start_pos, 1, &maze, false);
                    update_grid_text(&maze);
                    state = RETURN_START;
                    break;
                }

                flood_fill(&start_pos, 1, &maze, true);
                if (!traverse(&mouse, &maze)) {
                    log_msg("Traverse failed.");
                    state = DONE;
                    break;
                }

                if (is_at_start(&mouse)) {
                    log_msg("Returned to starting cell.");
                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);

                    if (maze.cells[start_pos[1]][start_pos[0]].dist < best_path) {
                        best_path = maze.cells[start_pos[1]][start_pos[0]].dist;
                        log_msg("Better path found!");
                    }
                    state = SPEED_RUN;
                    break;
                }

                if (is_maze_covered(&maze)) {
                    log_msg("Maze coverage exceeds 95%. Returning to start");
                    flood_fill(&start_pos, 1, &maze, false);
                    update_grid_text(&maze);
                    state = RETURN_START;
                    break;
                }

                update_grid_text(&maze);
                update_grid_walls(&maze);
                update_grid_colours(&maze);
                break;

            case SPEED_RUN:
                if (!follow(&mouse, &maze)) {
                    log_msg("Follow failed.");
                    state = DONE;
                    break;
                }

                if (is_at_goal(&mouse)) {
                    log_msg("Completed speed run.");
                    state = DONE;
                }
                break;
            
            default:
                state = DONE;
                break;
        }
    }
    return 0;
}