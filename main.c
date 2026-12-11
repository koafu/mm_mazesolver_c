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

    typedef enum {
        SEARCH_GOAL,
        RETURN_START,
        SPEED_RUN,
        DONE
    } State;

    State state = SEARCH_GOAL;
    Maze return_grid; 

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
                    log_msg("Maze center found");

                    return_grid = maze;
                    flood_fill(&start_pos, 1, &return_grid, false);
                    state = RETURN_START;
                }

                update_grid_text(&maze);
                update_grid_walls(&maze);
                update_grid_colours(&maze);
                break;

            case RETURN_START:
                update_grid_text(&return_grid);
                follow(&mouse, &return_grid);
                
                if (is_at_start(&mouse)) {
                    log_msg("Returned to starting cell.");

                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    state = SPEED_RUN;
                }
                break;

            case SPEED_RUN:
                update_grid_text(&maze);
                follow(&mouse, &maze);

                if (is_at_goal(&mouse)) {
                    log_msg("Completed speed run.");
                    state = DONE;
                }
                break;
            
            case DONE:
                break;
        }
    }
    return 0;
}