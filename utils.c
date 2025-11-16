#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>
#include <unistd.h> // For the sleep function
#include "utils.h"

// Calculate the "as the crow flies" distance between two coordinates
double haversine_distance(double lat1, double lon1, double lat2, double lon2) {
    // Convert from degrees to radians - math functions need radians
    lat1 = lat1 * M_PI / 180.0;
    lon1 = lon1 * M_PI / 180.0;
    lat2 = lat2 * M_PI / 180.0;
    lon2 = lon2 * M_PI / 180.0;
    
    // The famous Haversine formula - accounts for Earth's curvature
    double dlat = lat2 - lat1;
    double dlon = lon2 - lon1;
    double a = sin(dlat/2) * sin(dlat/2) + cos(lat1) * cos(lat2) * sin(dlon/2) * sin(dlon/2);
    double c = 2 * atan2(sqrt(a), sqrt(1-a));
    
    // Earth's average radius in km
    double radius = 6371.0;
    
    // Final distance calculation
    return radius * c;
}

// Get a random number between min and max (inclusive)
int random_int(int min, int max) {
    if (min > max) {
        // Someone mixed up the parameters - let's fix it
        int temp = min;
        min = max;
        max = temp;
    }
    
    return min + (rand() % (max - min + 1));
}

// Mix up the elements in an array
void shuffle_array(int *array, int size) {
    // Using Fisher-Yates - the proper way to randomize arrays
    for (int i = size - 1; i > 0; i--) {
        // Pick a random earlier element to swap with
        int j = rand() % (i + 1);
        
        // And swap them
        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;
    }
}

// Are these two strings the same?
bool string_equals(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return (a == NULL && b == NULL);
    }
    return strcmp(a, b) == 0;
}

// Generate a random arrangement of numbers
void create_permutation(int *perm, int size) {
    // Start with 0, 1, 2, 3...
    for (int i = 0; i < size; i++) {
        perm[i] = i;
    }
    
    // Then mix them up good
    shuffle_array(perm, size);
}

// Find where a value is in an array
int array_find(const int *array, int size, int value) {
    for (int i = 0; i < size; i++) {
        if (array[i] == value) {
            return i;  // Found it!
        }
    }
    return -1;  // Nope, not in there
}

// A safer version of strcpy that won't blow up
void safe_strcpy(char *dest, const char *src, size_t size) {
    if (size == 0) return;
    
    size_t i;
    for (i = 0; i < size - 1 && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    dest[i] = '\0';  // Always add that null terminator!
}

// Wipe the terminal screen clean
void clear_screen() {
#ifdef _WIN32
    system("cls");  // Windows needs this
#else
    system("clear");  // Mac/Linux uses this
#endif
}

// Our cute cat animation for the loading screen
void display_running_cat(int frames, int delay_ms) {
    const char* cat_frames[][3] = {
        {
            " /\\__/\\ ",
            "( =^.^=)",
            " (\") (\")"
        },
        {
            " /\\__/\\ ",
            "( =o.o=)",
            " (\") (\")"
        },
        {
            " /\\__/\\ ",
            "( =-.^=)",
            " (\") (\")"
        },
        {
            " /\\__/\\ ",
            "( =^.-=)",
            " (\") (\")"
        }
    };
    
    int num_cat_frames = 4;
    int positions = 70; // How wide is our terminal?
    
    for (int i = 0; i < frames; i++) {
        clear_screen();
        
        int frame_idx = i % num_cat_frames;
        int pos = i % positions;
        
        // Print our cat at different positions
        printf("\n\n");
        for (int j = 0; j < 3; j++) {
            for (int k = 0; k < pos; k++) {
                printf(" ");
            }
            printf("%s\n", cat_frames[frame_idx][j]);
        }
        
        printf("\n\n");
        printf("Loading GLOBAL TRAVELCATS");
        
        // The classic loading dot animation
        for (int k = 0; k < (i % 4); k++) {
            printf(".");
        }
        printf("\n");
        
        // Wait a bit before the next frame
        usleep(delay_ms * 1000); // usleep uses microseconds, so we convert
    }
}