#ifndef UTILS_H
#define UTILS_H

#include <stdlib.h>
#include <stdbool.h>

// Calculate Haversine distance between two points (in kilometers)
double haversine_distance(double lat1, double lon1, double lat2, double lon2);

// Generate random integer in range [min, max]
int random_int(int min, int max);

// Shuffle an array of integers
void shuffle_array(int *array, int size);

// Simple string comparison (case sensitive)
bool string_equals(const char *a, const char *b);

// Create a permutation of N elements
void create_permutation(int *perm, int size);

// Linear search in an array
int array_find(const int *array, int size, int value);

// Safe string copy (ensures null termination)
void safe_strcpy(char *dest, const char *src, size_t size);

// Clear screen function - cross-platform
void clear_screen();

// Display animated running cat
void display_running_cat(int frames, int delay_ms);

#endif