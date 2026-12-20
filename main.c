#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "mazesolver.h"
#include "mouse.h"
#include "speedsolver.h"

int main() {
    init_grid_colours();

    Mouse mouse;
    init_mouse(&mouse);

    Maze maze;
    init_maze_cells(&maze);
    init_maze_walls(&maze);

    update_grid_walls(&maze);
    update_grid_text(&maze);

    static Vertex graph[NUM_STATES];

    State state = SEARCH_GOAL;
    State next_state = state;
    bool entering = true;

    int n_completed = 0;
    int best_path = MAX_CELL_VALUE;

    while (state != DONE) {  
        switch (state) {
            case SEARCH_GOAL:
                if (entering) {
                    entering = false;
                }

                sense_walls(&mouse, &maze);
                flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, true);
                if (!traverse(&mouse, &maze)) {
                    log_msg("Traverse failed.");
                    next_state = DONE;
                    break;
                }

                if (is_at_goal(&mouse)) {
                    log_msg("Maze center found.");
                    n_completed++;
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
                    next_state = (n_completed >= 2) ? SPEED_RUN_DJK : SPEED_RUN_BFS;
                }
                break;

            case RETURN_EXPLORE: {
                bool new_cell = sense_walls(&mouse, &maze);

                if (entering) {
                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    best_path = maze.cells[start_pos[1]][start_pos[0]].dist;
                    entering = false;
                }

                if (new_cell && is_maze_solved(&maze)) {
                    log_msg("Optimal path proven. Returning to start...");
                    next_state = RETURN_START;
                    break;
                }

                if (new_cell && is_maze_covered(&maze)) {
                    log_msg("Maze coverage exceeds threshold. Returning to start");
                    next_state = RETURN_START;
                    break;
                }

                flood_fill(&start_pos, 1, &maze, true);
                if (!traverse(&mouse, &maze)) {
                    log_msg("Traverse failed.");
                    next_state = DONE;
                    break;
                }

                if (is_at_start(&mouse)) {
                    log_msg("Returned to starting cell. Starting speed run...");
                    next_state = SPEED_RUN_BFS;
                    break;
                }

                update_grid_text(&maze);
                update_grid_walls(&maze);
                update_grid_colours(&maze);
                break;
            }

            case SPEED_RUN_BFS:
                if (entering) {
                    flood_fill(goal_pos, NUM_GOAL_CELLS, &maze, false);
                    if (maze.cells[start_pos[1]][start_pos[0]].dist < best_path) {
                        best_path = maze.cells[start_pos[1]][start_pos[0]].dist;
                        log_msg("Better path found!");
                    }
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
                    log_msg("Completed speed run (BFS).");
                    n_completed++;
                    next_state = RETURN_START;
                }
                break;

            case SPEED_RUN_DJK:
                if (entering) {
                    init_vertices(graph, &maze);
                    if (!dijkstra(graph, goal_pos, NUM_GOAL_CELLS)) {
                        log_msg("Dijkstra failed.");
                        next_state = DONE;
                        break;
                    }
                    mouse.gx = 2 * mouse.x;
                    mouse.gy = 2 * mouse.y;
                    mouse.curr_vertex = NULL;
                    entering = false;
                }

                if (!graph_traverse(&mouse, graph, goal_pos, NUM_GOAL_CELLS)) {
                    log_msg("Graph traverse failed.");
                    next_state = DONE;
                    break;
                }

                if (is_at_goal(&mouse)) {
                    log_msg("Completed speed run (Dijkstra).");
                    n_completed++;
                    next_state = DONE;
                }
                break;

            default:
                next_state = DONE;
                break;
        }
        entering = (next_state != state);
        state = next_state;
    }
    return 0;
}