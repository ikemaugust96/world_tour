#ifndef GRAPH_H
#define GRAPH_H

#include "airport.h"

#define MAX_EDGES 500

typedef enum {
    COST = 0,
    DURATION = 1,
    DISTANCE = 2
} OptimizeMode;

typedef struct {
    int to;
    double cost;       // in dollars
    double duration;   // in hours
    double distance;   // in kilometers
} Edge;

typedef struct {
    Edge edges[MAX_EDGES];
    int edge_count;
} AdjList;

extern AdjList graph[MAX_AIRPORTS];

// Add an edge to the graph
void add_edge(int from, int to, double cost, double duration, double distance);

// Load routes from CSV file
int load_routes(const char *filename);

// Get neighbors of a vertex
const Edge* get_neighbors(int from, int *count);

// Get edge weight based on optimization mode
double get_edge_weight(const Edge *edge, OptimizeMode mode);

// Get weight between two airports (returns -1 if no direct connection)
double get_weight_between(int from, int to, OptimizeMode mode);

// Initialize the graph
void init_graph();

#endif