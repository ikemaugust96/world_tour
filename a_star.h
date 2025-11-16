#ifndef A_STAR_H
#define A_STAR_H

#include "graph.h"
#include "airport.h"

// Maximum number of steps in a path
#define MAX_PATH_LENGTH 100

// Path type for distinguishing between original and layover airports
typedef enum {
    ORIGINAL_AIRPORT = 0,  // User-specified airport
    LAYOVER_AIRPORT = 1    // Auto-added transfer airport
} PathType;

// Result structure to hold path information
typedef struct {
    int path[MAX_PATH_LENGTH];
    int path_length;
    double total_cost;
    double total_duration;
    double total_distance;
    PathType airport_types[MAX_PATH_LENGTH]; // Tracks if each airport is original or layover
} PathResult;

// Finding a route with potential layovers between two airports
bool find_route_with_layovers(int start, int goal, OptimizeMode mode, PathResult *result);

// Dijkstra search with a maximum limit on layover airports
bool dijkstra_search_with_layover_limit(int start, int goal, OptimizeMode mode, PathResult *result, int max_layovers);

// Main Dijkstra search function
bool dijkstra_search(int start, int goal, OptimizeMode mode, PathResult *result);

// Compute total weight for a path
void compute_path_totals(int *path, int path_length, PathResult *result);

// Compare two paths based on the optimization mode
int compare_paths(const PathResult *a, const PathResult *b, OptimizeMode mode);

// Print path details
void print_path_details(const PathResult *result);

// Print the top N paths
void print_top_paths(PathResult *paths, int count, OptimizeMode mode);

#endif