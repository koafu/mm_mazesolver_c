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
                    state = DONE;
                }
                break;

            case SPEED_RUN:
                state = DONE;
                break;
            
            case DONE:
                break;
        }
    }


//     bool goal_found = false;
//     while (!goal_found) {
//         sense_walls(&mouse, &maze);
//         update_grid_walls(&maze);
//         flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, true);
//         update_grid_text(&maze);
// 
//         if (!traverse(&mouse, &maze)) {
//             log_msg("Traverse failed.");
//             break;
//         }
//         update_grid_walls(&maze);
//         update_grid_colours(&maze);
// 
//         for (int i = 0; i < NUM_GOAL_CELLS; i++) {
//             if (mouse.x == goal_pos[i][0] && mouse.y == goal_pos[i][1]) {
//                 log_msg("Maze center found.");
//                 goal_found = true;
//             }
//         }
//     }
// 
//     flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
//     update_grid_text(&maze);
//     reconstruct_path(&maze);
// 
    return 0;
}