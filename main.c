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

    bool goal_found = false;
    while (!goal_found) {
        sense_walls(&mouse, &maze);
        update_grid_walls(&maze);
        flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, true);
        update_grid_text(&maze);

        if (!traverse(&mouse, &maze)) {
            log_msg("Traverse failed.");
            break;
        }
        update_grid_walls(&maze);
        update_grid_colours(&maze);

        for (int i = 0; i < NUM_GOAL_CELLS; i++) {
            if (mouse.x == goal_pos[i][0] && mouse.y == goal_pos[i][1]) {
                log_msg("Maze center found.");
                goal_found = true;
            }
        }
    }

    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
    update_grid_text(&maze);
    reconstruct_path(&maze);

    return 0;
}