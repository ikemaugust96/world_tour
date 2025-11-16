#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "graph.h"
#include "airport.h"

AdjList graph[MAX_AIRPORTS];

// Set up our flight network
void init_graph() {
    for (int i = 0; i < MAX_AIRPORTS; i++) {
        graph[i].edge_count = 0;
    }
}

// Create a flight connection between airports
void add_edge(int from, int to, double cost, double duration, double distance) {
    if (from < 0 || from >= MAX_AIRPORTS || to < 0 || to >= MAX_AIRPORTS) {
        fprintf(stderr, "Invalid airport indices: %d -> %d\n", from, to);
        return;
    }
    
    if (graph[from].edge_count >= MAX_EDGES) {
        fprintf(stderr, "Maximum edge count reached for airport index %d\n", from);
        return;
    }
    
    Edge e = {to, cost, duration, distance};
    graph[from].edges[graph[from].edge_count++] = e;
}

// Load all the flight routes from our data file
int load_routes(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Failed to open routes file: %s\n", filename);
        return 0;
    }
    
    init_graph();
    
    char line[1024];
    // Skip the CSV header row
    fgets(line, sizeof(line), fp);
    
    int route_count = 0;
    
    while (fgets(line, sizeof(line), fp)) {
        char from_iata[MAX_IATA_CODE];
        char to_iata[MAX_IATA_CODE];
        double cost, duration, distance;
        
        sscanf(line, "%3[^,],%3[^,],%lf,%lf,%lf", 
               from_iata, to_iata, &cost, &duration, &distance);
        
        int from_idx = get_airport_index(from_iata);
        int to_idx = get_airport_index(to_iata);
        
        if (from_idx >= 0 && to_idx >= 0) {
            add_edge(from_idx, to_idx, cost, duration, distance);
            route_count++;
        } else {
            if (from_idx < 0) {
                fprintf(stderr, "Airport not found: %s\n", from_iata);
            }
            if (to_idx < 0) {
                fprintf(stderr, "Airport not found: %s\n", to_iata);
            }
        }
    }
    
    fclose(fp);
    return route_count;
}

// Get all outgoing flights from an airport
const Edge* get_neighbors(int from, int *count) {
    if (from < 0 || from >= MAX_AIRPORTS) {
        *count = 0;
        return NULL;
    }
    
    *count = graph[from].edge_count;
    return graph[from].edges;
}

// Figure out what "cost" means based on what we're optimizing for
double get_edge_weight(const Edge *edge, OptimizeMode mode) {
    switch (mode) {
        case COST:
            return edge->cost;  // Dollars and cents
        case DURATION:
            return edge->duration;  // Hours in the air
        case DISTANCE:
            return edge->distance;  // Kilometers between airports
        default:
            return edge->cost;  // When in doubt, follow the money
    }
}

// Check if we can fly directly between two airports
double get_weight_between(int from, int to, OptimizeMode mode) {
    if (from < 0 || from >= MAX_AIRPORTS || to < 0 || to >= MAX_AIRPORTS) {
        return -1;
    }
    
    for (int i = 0; i < graph[from].edge_count; i++) {
        if (graph[from].edges[i].to == to) {
            return get_edge_weight(&graph[from].edges[i], mode);
        }
    }
    
    return -1;  // No direct flight available
}