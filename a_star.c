#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <float.h>
#include "a_star.h"
#include "graph.h"
#include "utils.h"
#include "airport.h"

// Node for our pathfinding - basically represents an airport we're considering
typedef struct Node {
    int airport_index;
    double g_score;         // How much it cost to get here from the start
    double f_score;         // Total expected cost (g_score + heuristic)
    struct Node *parent;    // Where we came from (to trace the path back)
    struct Node *next;      // Linked list pointer for our queues
    int depth;              // How many layovers we've used to get here
} Node;

// Our priority queue is just a sorted linked list
typedef struct {
    Node *head;
} PriorityQueue;

// Start with an empty queue
void init_queue(PriorityQueue *queue) {
    queue->head = NULL;
}

// Add a node to the queue, keeping it sorted by f_score
void insert_queue(PriorityQueue *queue, Node *node) {
    // If queue is empty or this is better than our best option
    if (queue->head == NULL || node->f_score < queue->head->f_score) {
        node->next = queue->head;
        queue->head = node;
        return;
    }
    
    // Find where this node belongs in our sorted list
    Node *current = queue->head;
    while (current->next != NULL && current->next->f_score <= node->f_score) {
        current = current->next;
    }
    
    // Insert it in the right spot
    node->next = current->next;
    current->next = node;
}

// Grab the best option from the queue (lowest f_score)
Node* pop_queue(PriorityQueue *queue) {
    if (queue->head == NULL) {
        return NULL;
    }
    
    Node *node = queue->head;
    queue->head = node->next;
    node->next = NULL;
    return node;
}

// See if we've already considered this airport
Node* find_in_queue(PriorityQueue *queue, int airport_index) {
    Node *current = queue->head;
    while (current != NULL) {
        if (current->airport_index == airport_index) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

// Take a node out of the queue (when we find a better path to it)
void remove_from_queue(PriorityQueue *queue, Node *node) {
    if (queue->head == NULL || node == NULL) {
        return;
    }
    
    // Special case if it's at the front
    if (queue->head == node) {
        queue->head = node->next;
        return;
    }
    
    // Look for it in the list
    Node *current = queue->head;
    while (current->next != NULL && current->next != node) {
        current = current->next;
    }
    
    // If we found it, skip over it
    if (current->next == node) {
        current->next = node->next;
    }
}

// Our heuristic is zeroed out to make A* behave like Dijkstra
// This ensures we always find optimal paths
double heuristic(int from, int to) {
    // We could use Haversine distance here, but for now we're basically
    // running Dijkstra's algorithm (A* with h(n)=0)
    (void)from; // Silence unused parameter warnings
    (void)to;
    return 0.0;
}

// Create a new node for our pathfinding
Node* create_node(int airport_index, double g_score, double f_score, Node *parent) {
    Node *node = (Node*)malloc(sizeof(Node));
    if (node == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }
    
    node->airport_index = airport_index;
    node->g_score = g_score;
    node->f_score = f_score;
    node->parent = parent;
    node->next = NULL;
    node->depth = 0; // Start with no layovers
    
    return node;
}

// Free all nodes in a queue
void free_queue(PriorityQueue *queue) {
    Node *current = queue->head;
    while (current != NULL) {
        Node *temp = current;
        current = current->next;
        free(temp);
    }
    queue->head = NULL;
}

// Trace the path back from the goal to the start
void reconstruct_path(Node *goal_node, PathResult *result) {
    if (goal_node == NULL || result == NULL) {
        return;
    }
    
    // Count how many steps are in the path
    int length = 0;
    Node *current = goal_node;
    while (current != NULL) {
        length++;
        current = current->parent;
    }
    
    // Make sure the path isn't too long
    if (length > MAX_PATH_LENGTH) {
        fprintf(stderr, "Path too long (max: %d, actual: %d)\n", MAX_PATH_LENGTH, length);
        return;
    }
    
    // Fill the path array from start to goal
    result->path_length = length;
    int *path = result->path;
    
    current = goal_node;
    for (int i = length - 1; i >= 0; i--) {
        path[i] = current->airport_index;
        current = current->parent;
    }
    
    // Calculate the total cost, duration, and distance
    compute_path_totals(path, length, result);
}

// Calculate the total weights for a path
void compute_path_totals(int *path, int path_length, PathResult *result) {
    if (path == NULL || path_length <= 1 || result == NULL) {
        printf("Invalid path parameters: path=%p, length=%d, result=%p\n", 
               (void*)path, path_length, (void*)result);
        return;
    }
    
    result->total_cost = 0.0;
    result->total_duration = 0.0;
    result->total_distance = 0.0;
    
    for (int i = 0; i < path_length - 1; i++) {
        int from = path[i];
        int to = path[i + 1];
        
        if (from < 0 || from >= airport_count || to < 0 || to >= airport_count) {
            printf("Invalid airport indices: from=%d, to=%d (max=%d)\n", 
                   from, to, airport_count-1);
            continue;
        }
        
        // Find the edge between these airports
        bool found = false;
        for (int j = 0; j < graph[from].edge_count; j++) {
            if (graph[from].edges[j].to == to) {
                Edge *edge = &graph[from].edges[j];
                result->total_cost += edge->cost;
                result->total_duration += edge->duration;
                result->total_distance += edge->distance;
                found = true;
                break;
            }
        }
        
        if (!found) {
            // No direct flight found between these airports
        }
    }
}

// Let's find the best route between two airports
bool dijkstra_search(int start, int goal, OptimizeMode mode, PathResult *result) {
    if (start < 0 || start >= airport_count || goal < 0 || goal >= airport_count) {
        return false;
    }
    
    // Set up our tracking data structures
    PriorityQueue open_list;   // Airports we're considering
    PriorityQueue closed_list; // Airports we're done with
    init_queue(&open_list);
    init_queue(&closed_list);
    
    // Start exploring from our origin airport
    double h_score = heuristic(start, goal);
    Node *start_node = create_node(start, 0.0, h_score, NULL);
    insert_queue(&open_list, start_node);
    
    while (open_list.head != NULL) {
        // Grab the most promising airport to explore next
        Node *current = pop_queue(&open_list);
        
        // Sweet, we've reached our destination!
        if (current->airport_index == goal) {
            reconstruct_path(current, result);
            free_queue(&open_list);
            free_queue(&closed_list);
            return true;
        }
        
        // Mark this airport as fully explored
        insert_queue(&closed_list, current);
        
        // Check all the flights out of this airport
        int neighbor_count;
        const Edge *edges = get_neighbors(current->airport_index, &neighbor_count);
        
        // Try each connecting flight
        for (int i = 0; i < neighbor_count; i++) {
            int neighbor_index = edges[i].to;
            
            // Skip airports we've already fully explored
            if (find_in_queue(&closed_list, neighbor_index) != NULL) {
                continue;
            }
            
            // Calculate the cost via this route
            double edge_weight = get_edge_weight(&edges[i], mode);
            double tentative_g_score = current->g_score + edge_weight;
            
            // Have we seen this airport before?
            Node *neighbor_node = find_in_queue(&open_list, neighbor_index);
            
            if (neighbor_node == NULL) {
                // First time seeing this airport - add it to our possibilities
                double h = heuristic(neighbor_index, goal); // Always 0 in our case
                neighbor_node = create_node(neighbor_index, tentative_g_score, 
                                           tentative_g_score + h, current);
                insert_queue(&open_list, neighbor_node);
            } else if (tentative_g_score < neighbor_node->g_score) {
                // Found a better way to get to this airport! Update our records
                remove_from_queue(&open_list, neighbor_node);
                neighbor_node->g_score = tentative_g_score;
                neighbor_node->f_score = tentative_g_score + heuristic(neighbor_index, goal);
                neighbor_node->parent = current;
                insert_queue(&open_list, neighbor_node);
            }
        }
    }
    
    // We tried everything and couldn't reach the destination
    free_queue(&open_list);
    free_queue(&closed_list);
    return false;
}

// Try to find the best path while limiting layovers
bool dijkstra_search_with_layover_limit(int start, int goal, OptimizeMode mode, PathResult *result, int max_layovers) {
    if (start < 0 || start >= airport_count || goal < 0 || goal >= airport_count) {
        return false;
    }
    
    // Set up our tracking data structures
    PriorityQueue open_list;   // Airports we're considering
    PriorityQueue closed_list; // Airports we're done with
    init_queue(&open_list);
    init_queue(&closed_list);
    
    // Start exploring from our origin airport
    double h_score = heuristic(start, goal);
    Node *start_node = create_node(start, 0.0, h_score, NULL);
    start_node->depth = 0; // Start with no layovers
    insert_queue(&open_list, start_node);
    
    while (open_list.head != NULL) {
        // Grab the most promising airport to explore next
        Node *current = pop_queue(&open_list);
        
        // Sweet, we've reached our destination!
        if (current->airport_index == goal) {
            reconstruct_path(current, result);
            
            // Mark all intermediate airports as layovers
            for (int i = 1; i < result->path_length - 1; i++) {
                result->airport_types[i] = LAYOVER_AIRPORT;
            }
            // Make sure origin and destination aren't marked as layovers
            result->airport_types[0] = ORIGINAL_AIRPORT;
            result->airport_types[result->path_length - 1] = ORIGINAL_AIRPORT;
            
            free_queue(&open_list);
            free_queue(&closed_list);
            return true;
        }
        
        // Skip this airport if we've hit the layover limit
        if (current->depth >= max_layovers + 1) {
            insert_queue(&closed_list, current);
            continue;
        }
        
        // Mark this airport as fully explored
        insert_queue(&closed_list, current);
        
        // Check all the flights out of this airport
        int neighbor_count;
        const Edge *edges = get_neighbors(current->airport_index, &neighbor_count);
        
        // Try each connecting flight
        for (int i = 0; i < neighbor_count; i++) {
            int neighbor_index = edges[i].to;
            
            // Skip airports we've already fully explored
            if (find_in_queue(&closed_list, neighbor_index) != NULL) {
                continue;
            }
            
            // Calculate the cost via this route
            double edge_weight = get_edge_weight(&edges[i], mode);
            double tentative_g_score = current->g_score + edge_weight;
            
            // Have we seen this airport before?
            Node *neighbor_node = find_in_queue(&open_list, neighbor_index);
            
            if (neighbor_node == NULL) {
                // First time seeing this airport - add it to our possibilities
                double h = heuristic(neighbor_index, goal); // Always 0 in our case
                neighbor_node = create_node(neighbor_index, tentative_g_score, 
                                           tentative_g_score + h, current);
                neighbor_node->depth = current->depth + 1;
                insert_queue(&open_list, neighbor_node);
            } else if (tentative_g_score < neighbor_node->g_score) {
                // Found a better way to get to this airport! Update our records
                remove_from_queue(&open_list, neighbor_node);
                neighbor_node->g_score = tentative_g_score;
                neighbor_node->f_score = tentative_g_score + heuristic(neighbor_index, goal);
                neighbor_node->parent = current;
                neighbor_node->depth = current->depth + 1;
                insert_queue(&open_list, neighbor_node);
            }
        }
    }
    
    // We tried everything and couldn't reach the destination
    free_queue(&open_list);
    free_queue(&closed_list);
    return false;
}

// Compare two paths based on the optimization mode
int compare_paths(const PathResult *a, const PathResult *b, OptimizeMode mode) {
    if (a == NULL || b == NULL) {
        return 0;
    }
    
    double a_value, b_value;
    
    switch (mode) {
        case COST:
            a_value = a->total_cost;
            b_value = b->total_cost;
            break;
        case DURATION:
            a_value = a->total_duration;
            b_value = b->total_duration;
            break;
        case DISTANCE:
            a_value = a->total_distance;
            b_value = b->total_distance;
            break;
        default:
            return 0;
    }
    
    if (a_value < b_value) return -1;
    if (a_value > b_value) return 1;
    return 0;
}

// Print path details
void print_path_details(const PathResult *result) {
    if (result == NULL || result->path_length <= 0) {
        printf("No valid path\n");
        return;
    }
    
    // Print path with layover indicators
    printf("Path: ");
    for (int i = 0; i < result->path_length; i++) {
        int idx = result->path[i];
        printf("%s (%s)", airports[idx].iata, airports[idx].city);
        
        // Add layover indicator if applicable
        if (result->airport_types[i] == LAYOVER_AIRPORT) {
            printf(" [layover]");
        }
        
        if (i < result->path_length - 1) {
            printf(" → ");
        }
    }
    printf("\n");
    
    // Print stats
    printf("Total Cost: $%.2f\n", result->total_cost);
    printf("Total Duration: %.2f hours\n", result->total_duration);
    printf("Total Distance: %.2f km\n", result->total_distance);
    
    // Print layover information
    bool has_layovers = false;
    for (int i = 0; i < result->path_length; i++) {
        if (result->airport_types[i] == LAYOVER_AIRPORT) {
            has_layovers = true;
            break;
        }
    }
    
    if (has_layovers) {
        printf("\n* Note: Layover airports were automatically added where direct flights were not available:\n");
        
        for (int i = 1; i < result->path_length - 1; i++) {
            if (result->airport_types[i] == LAYOVER_AIRPORT) {
                int prev_idx = result->path[i-1];
                int curr_idx = result->path[i];
                int next_idx = result->path[i+1];
                
                printf("  - %s (%s) is a transfer airport between %s (%s) and %s (%s).\n", 
                       airports[curr_idx].iata, airports[curr_idx].city,
                       airports[prev_idx].iata, airports[prev_idx].city,
                       airports[next_idx].iata, airports[next_idx].city);
            }
        }
    }
}

// Print the top N paths
void print_top_paths(PathResult *paths, int count, OptimizeMode mode) {
    if (paths == NULL || count <= 0) {
        return;
    }
    
    const char *mode_str;
    switch (mode) {
        case COST:
            mode_str = "cost";
            break;
        case DURATION:
            mode_str = "duration";
            break;
        case DISTANCE:
            mode_str = "distance";
            break;
        default:
            mode_str = "unknown";
    }
    
    printf("\nTop %d paths by %s:\n", count, mode_str);
    printf("========================\n");
    
    // Count how many paths have non-zero weights
    int real_paths = 0;
    for (int i = 0; i < count; i++) {
        double value = 0.0;
        switch (mode) {
            case COST: value = paths[i].total_cost; break;
            case DURATION: value = paths[i].total_duration; break;
            case DISTANCE: value = paths[i].total_distance; break;
        }
        
        if (value > 0.0) {
            real_paths++;
        }
    }
    
    if (real_paths == 0) {
        printf("\nNo fully connected paths found. Try running the program again with different random airports.\n");
        return;
    }
    
    int shown = 0;
    for (int i = 0; i < count; i++) {
        double value = 0.0;
        switch (mode) {
            case COST: value = paths[i].total_cost; break;
            case DURATION: value = paths[i].total_duration; break;
            case DISTANCE: value = paths[i].total_distance; break;
        }
        
        if (value > 0.0) {
            printf("\n#%d: ", shown + 1);
            print_path_details(&paths[i]);
            printf("\n");
            shown++;
        }
    }
    
    if (shown < count) {
        printf("\nOnly %d paths with direct connections were found.\n", shown);
    }
}

// Try to find the best path while limiting layovers
bool find_route_with_layovers(int start, int goal, OptimizeMode mode, PathResult *result) {
    // Let's see if there's a direct flight first - that would be ideal
    memset(result, 0, sizeof(PathResult));
    result->path[0] = start;
    result->path[1] = goal;
    result->path_length = 2;
    result->airport_types[0] = ORIGINAL_AIRPORT;
    result->airport_types[1] = ORIGINAL_AIRPORT;

    // Check if direct flight exists
    compute_path_totals(result->path, result->path_length, result);
    
    // If we got any non-zero values, we have a direct flight!
    if (result->total_cost > 0 || result->total_duration > 0 || result->total_distance > 0) {
        return true; // Direct flight - easy!
    }
    
    // No direct flight? Let's try with at most 2 layovers
    // (Most people don't want more than 1-2 connections)
    if (dijkstra_search_with_layover_limit(start, goal, mode, result, 2)) {
        return true;
    }
    
    // Still no luck? Let's try with up to 4 layovers
    // (Getting desperate, but still reasonable)
    if (dijkstra_search_with_layover_limit(start, goal, mode, result, 4)) {
        return true;
    }
    
    // Last resort - find ANY path, no matter how many layovers
    // (Better than saying "no path found" if there is one)
    if (dijkstra_search(start, goal, mode, result)) {
        // Found a path! Mark all the intermediate stops as layovers
        for (int i = 1; i < result->path_length - 1; i++) {
            result->airport_types[i] = LAYOVER_AIRPORT;
        }
        // Make sure origin and destination aren't marked as layovers
        result->airport_types[0] = ORIGINAL_AIRPORT;
        result->airport_types[result->path_length - 1] = ORIGINAL_AIRPORT;
        
        return true;
    }
    
    // If we get here, there's no way to connect these airports at all
    return false;
}