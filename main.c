#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <float.h>
#include <stdbool.h>
#include "airport.h"
#include "graph.h"
#include "utils.h"
#include "a_star.h"

#define MAX_COUNTRIES_PER_CONTINENT 100
#define MAX_ITINERARY_LENGTH 20
#define TOP_PATHS_COUNT 3
#define MAX_CONTINENTS 6

// A few handy helpers
int min(int a, int b) {
    return (a < b) ? a : b;
}

int factorial(int n) {
    int result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

// Start with a clean slate for our path results
void PathResult_init(PathResult *result) {
    if (result) {
        result->path_length = 0;
        result->total_cost = DBL_MAX;
        result->total_duration = DBL_MAX;
        result->total_distance = DBL_MAX;
    }
}

// Generate the next permutation in lexicographic order
// (Used for trying all possible routes between airports)
bool next_permutation(int *array, int size) {
    // Step 1: Find the largest index k where a[k] < a[k+1]
    int k = -1;
    for (int i = 0; i < size - 1; i++) {
        if (array[i] < array[i + 1]) {
            k = i;
        }
    }
    
    // If no such k exists, we've gone through all permutations
    if (k == -1) {
        return false;
    }
    
    // Step 2: Find the largest index l > k where a[k] < a[l]
    int l = k + 1;
    for (int i = k + 2; i < size; i++) {
        if (array[k] < array[i]) {
            l = i;
        }
    }
    
    // Step 3: Swap a[k] and a[l]
    int temp = array[k];
    array[k] = array[l];
    array[l] = temp;
    
    // Step 4: Reverse everything after position k
    int left = k + 1;
    int right = size - 1;
    while (left < right) {
        temp = array[left];
        array[left] = array[right];
        array[right] = temp;
        left++;
        right--;
    }
    
    return true;
}

// Keep track of our dream vacation stops
typedef struct {
    int airport_indices[MAX_ITINERARY_LENGTH];
    int count;
} Itinerary;

// Show our fancy cat-themed welcome screen
void display_welcome() {
    printf("\n");
    printf(" /\\__/\\ \n");
    printf("( =^.^=)\n");
    printf(" (\") (\")\n");
    printf("\n");
    printf("=====================================================\n");
    printf("                  GLOBAL TRAVELCATS                 \n");
    printf("           Plan your multi-continent journey        \n");
    printf("                                                    \n");
    printf("        Group members: Wenxuan Yang(Ikem),          \n");
    printf("                      Yi Feng(Hana)                 \n");
    printf("=====================================================\n\n");
}

// Ask the user how ambitious their travel plans are
void get_user_preferences(int *num_continents, int *countries_per_continent) {
    printf("How many continents would you like to visit? (2-6): ");
    scanf("%d", num_continents);
    
    // Can't go too crazy or too boring
    while (*num_continents < 2 || *num_continents > 6) {
        printf("Please enter a number between 2 and 6: ");
        scanf("%d", num_continents);
    }
    
    printf("How many countries per continent? (1-3): ");
    scanf("%d", countries_per_continent);
    
    // Keep it reasonable
    while (*countries_per_continent < 1 || *countries_per_continent > 3) {
        printf("Please enter a number between 1 and 3: ");
        scanf("%d", countries_per_continent);
    }
}

// What's most important to the traveler?
OptimizeMode get_optimization_mode() {
    int choice;
    printf("\nOptimization mode:\n");
    printf("1 - Lowest Cost ($)\n");
    printf("2 - Shortest Time (hours)\n");
    printf("3 - Shortest Distance (km)\n");
    printf("Choose optimization mode (1-3): ");
    scanf("%d", &choice);
    
    // Make sure it's a valid option
    while (choice < 1 || choice > 3) {
        printf("Please enter a number between 1 and 3: ");
        scanf("%d", &choice);
    }
    
    return (OptimizeMode)(choice - 1);  // Convert to our 0-based enum
}

// Find our home base in Seattle
int find_seattle_airport() {
    // First try the airport code
    for (int i = 0; i < airport_count; i++) {
        if (strcmp(airports[i].iata, "SEA") == 0) {
            return i;
        }
    }
    
    // Maybe it's listed by city name instead?
    for (int i = 0; i < airport_count; i++) {
        if (strcmp(airports[i].city, "Seattle") == 0) {
            return i;
        }
    }
    
    return -1;  // Uh oh, can't find Seattle!
}

// We're starting our journey from Seattle
bool add_seattle_start(Itinerary *itinerary) {
    // Look up SEA airport code
    int seattle_idx = get_airport_index("SEA");
    if (seattle_idx == -1) {
        return false;  // Seattle not found - something's wrong with our data
    }
    
    // Add Seattle as our first stop
    itinerary->airport_indices[0] = seattle_idx;
    itinerary->count = 1;
    
    return true;
}

// Pick which continents to visit on our journey
static int select_continents_to_visit(int num_continents_requested, const char *exclude_continent, char selected_continents[][MAX_CONTINENT_NAME]) {
    // Make a list of continents we can visit (excluding our start point)
    char available_continents[MAX_CONTINENTS][MAX_CONTINENT_NAME];
    int available_count = 0;
    for (int i = 0; i < get_continent_count(); i++) {
        const char *continent_name = get_continent_name(i);
        if (strcmp(continent_name, exclude_continent) != 0) {
            strncpy(available_continents[available_count], continent_name, MAX_CONTINENT_NAME - 1);
            available_continents[available_count][MAX_CONTINENT_NAME - 1] = '\0';
            available_count++;
        }
    }

    // Make sure we're not asking for more than what's available
    int num_to_select = min(num_continents_requested - 1, available_count); // -1 because exclude_continent is added separately

    int selected_count = 0;
    // We always include our starting continent
    strncpy(selected_continents[selected_count], exclude_continent, MAX_CONTINENT_NAME - 1);
    selected_continents[selected_count][MAX_CONTINENT_NAME - 1] = '\0';
    selected_count++;

    // Randomly pick the rest of our destinations
    for (int i = 0; i < num_to_select; i++) {
        int random_idx = rand() % (available_count - i);
        strncpy(selected_continents[selected_count], available_continents[random_idx], MAX_CONTINENT_NAME - 1);
        selected_continents[selected_count][MAX_CONTINENT_NAME - 1] = '\0';
        selected_count++;

        // Remove the one we just picked from our options
        memmove(available_continents[random_idx], available_continents[available_count - 1 - i], MAX_CONTINENT_NAME);
    }
    return selected_count;
}

// Find interesting airports to visit on each continent
static void select_airports_for_itinerary(Itinerary *itinerary, const char selected_continents[][MAX_CONTINENT_NAME], int selected_continent_count, int countries_per_continent) {
    // We'll track countries and how well-connected their airports are
    typedef struct {
        char country_name[MAX_COUNTRY_NAME];
        int highest_routecount;
        int airport_idx;
    } CountryInfo;

    // Go through each continent we want to visit
    for (int c = 0; c < selected_continent_count; c++) {
        const char *continent_name = selected_continents[c];

        // Get a list of countries on this continent
        char countries[MAX_COUNTRIES_PER_CONTINENT][MAX_COUNTRY_NAME];
        int countries_count = get_countries_in_continent(continent_name, countries, MAX_COUNTRIES_PER_CONTINENT);

        if (countries_count == 0) {
            continue;  // No countries found on this continent (or no data)
        }

        // Find the busiest airports in each country
        CountryInfo country_infos[MAX_COUNTRIES_PER_CONTINENT];
        int valid_country_count = 0;

        for (int i = 0; i < countries_count; i++) {
            int airport_idx = get_highest_routecount_airport_by_country(countries[i]);
            if (airport_idx != -1) {
                strncpy(country_infos[valid_country_count].country_name, countries[i], MAX_COUNTRY_NAME - 1);
                country_infos[valid_country_count].country_name[MAX_COUNTRY_NAME - 1] = '\0';
                country_infos[valid_country_count].highest_routecount = airports[airport_idx].route_count;
                country_infos[valid_country_count].airport_idx = airport_idx;
                valid_country_count++;
            }
        }

        // Sort by connectivity - most connected airports first
        for (int i = 0; i < valid_country_count - 1; i++) {
            for (int j = 0; j < valid_country_count - i - 1; j++) {
                if (country_infos[j].highest_routecount < country_infos[j + 1].highest_routecount) {
                    // Swap them
                    CountryInfo temp = country_infos[j];
                    country_infos[j] = country_infos[j + 1];
                    country_infos[j + 1] = temp;
                }
            }
        }

        // Pick the best countries to visit on this continent
        int countries_to_select = min(countries_per_continent, valid_country_count);
        for (int i = 0; i < countries_to_select; i++) {
            // We want some variety, so pick a random airport in the country
            // (not necessarily the biggest/busiest one)
            int airport_idx = get_random_airport_by_country(country_infos[i].country_name);
            
            // Don't duplicate Seattle when processing North America
            if (!(c == 0 && airport_idx == itinerary->airport_indices[0])) {
                if (itinerary->count < MAX_ITINERARY_LENGTH) {
                    itinerary->airport_indices[itinerary->count++] = airport_idx;
                }
            }
        }
    }
}

// Create our dream vacation itinerary
bool build_itinerary(Itinerary *itinerary, int num_continents, int countries_per_continent) {
    // Home sweet home - Seattle is our starting point
    if (!add_seattle_start(itinerary)) {
        fprintf(stderr, "Error: Could not find Seattle airport (SEA).\n");
        return false;
    }
    int seattle_idx = itinerary->airport_indices[0];
    const char *seattle_continent = airports[seattle_idx].continent;

    // Pick continents to explore
    char selected_continents[MAX_CONTINENTS][MAX_CONTINENT_NAME];
    int selected_continent_count = select_continents_to_visit(num_continents, seattle_continent, selected_continents);

    // Choose airports in each continent/country
    select_airports_for_itinerary(itinerary, selected_continents, selected_continent_count, countries_per_continent);

    // We always come back home to Seattle at the end
    if (itinerary->count == 0 || itinerary->airport_indices[itinerary->count - 1] != seattle_idx) {
         if (itinerary->count < MAX_ITINERARY_LENGTH) {
            itinerary->airport_indices[itinerary->count++] = seattle_idx;
         } else {
             fprintf(stderr, "Warning: Itinerary full, cannot add Seattle as endpoint.\n");
         }
    }

    if (itinerary->count < 2) {
        fprintf(stderr, "Error: Not enough airports selected for a valid itinerary.\n");
        return false;
    }

    return true;
}

// Figure out the best order to visit our chosen destinations
void find_optimal_paths(Itinerary *itinerary, OptimizeMode mode, PathResult *top_paths, int *top_count) {
    if (itinerary == NULL || itinerary->count < 2) {
        return;
    }
    
    // How many different ways can we arrange our destinations?
    int num_middle_airports = itinerary->count - 2;  // Excluding start/end Seattle
    int total_perms = 1;
    for (int i = 2; i <= num_middle_airports; i++) {
        total_perms *= i;
    }
    
    printf("\nCalculating optimal routes through %d intermediary airports...\n", num_middle_airports);
    printf("Will evaluate %d different route orders.\n", total_perms);
    
    if (total_perms > 5000) {
        printf("This might take a while. Maybe grab a coffee? ☕\n\n");
    }
    
    // Seattle is our home base - start and end there
    int start_idx = itinerary->airport_indices[0];
    int end_idx = itinerary->airport_indices[itinerary->count - 1]; // Also Seattle

    // Make a list of all the places we want to visit (except start/end)
    int middle_airports[MAX_ITINERARY_LENGTH - 2];
    for (int i = 1; i < itinerary->count - 1; i++) {
        middle_airports[i - 1] = itinerary->airport_indices[i];
    }

    // Set up our top route tracking
    for (int i = 0; i < TOP_PATHS_COUNT; i++) {
        PathResult_init(&top_paths[i]);
    }
    *top_count = TOP_PATHS_COUNT;

    // Progress tracking - this could take a while
    int evaluated = 0;
    int progress_milestone = total_perms / 20; // Update progress every 5%
    if (progress_milestone < 1) progress_milestone = 1;
    time_t start_time = time(NULL);

    // Try each possible order of destinations
    do {
        // Build the full route: Seattle -> [various destinations] -> Seattle
        int test_path[MAX_ITINERARY_LENGTH];
        test_path[0] = start_idx; // Seattle
        
        // Add the middle destinations in current order
        for (int i = 0; i < num_middle_airports; i++) {
            test_path[i+1] = middle_airports[i];
        }
        
        test_path[num_middle_airports + 1] = end_idx; // Back to Seattle
        int current_path_length = num_middle_airports + 2;

        PathResult result;
        PathResult_init(&result);

        double total_cost = 0;
        double total_duration = 0;
        double total_distance = 0;
        bool path_valid = true;

        // Check each leg of the journey
        for (int i = 0; i < current_path_length - 1; i++) {
            int from_idx = test_path[i];
            int to_idx = test_path[i+1];
            
            // Find the best route for this segment
            PathResult segment;
            bool found = find_route_with_layovers(from_idx, to_idx, mode, &segment);
            
            if (!found || segment.path_length == 0) {
                path_valid = false;  // Can't get there from here
                break;
            }
            
            // Add this segment's stats to our running total
            total_cost += segment.total_cost;
            total_duration += segment.total_duration;
            total_distance += segment.total_distance;
            
            // Build the full path including any layovers
            if (result.path_length == 0) {
                // First segment: include everything
                for (int j = 0; j < segment.path_length; j++) {
                    result.path[result.path_length] = segment.path[j];
                    result.airport_types[result.path_length] = segment.airport_types[j];
                    result.path_length++;
                }
            } else {
                // Later segments: skip the first airport (already included from previous leg)
                for (int j = 1; j < segment.path_length; j++) {
                    result.path[result.path_length] = segment.path[j];
                    result.airport_types[result.path_length] = segment.airport_types[j];
                    result.path_length++;
                }
            }
        }
        
        if (path_valid) {
            // Record the final stats for this route
            result.total_cost = total_cost;
            result.total_duration = total_duration;
            result.total_distance = total_distance;
            
            // See if this route makes our top 3
            for (int i = 0; i < *top_count; i++) {
                if (compare_paths(&result, &top_paths[i], mode) < 0) {
                    // This one's better! Insert it and shift others down
                    for (int j = *top_count - 1; j > i; j--) {
                        top_paths[j] = top_paths[j-1];
                    }
                    top_paths[i] = result;
                    break;
                }
            }
        }
        
        // Track our progress
        evaluated++;
        
        // Show a progress bar so the user knows we're working
        if (evaluated % progress_milestone == 0 || evaluated == total_perms) {
            double percent = (double)evaluated / total_perms * 100.0;
            time_t current_time = time(NULL);
            int elapsed_seconds = (int)difftime(current_time, start_time);
            
            // How much longer will this take?
            int est_total_seconds = 0;
            if (evaluated > 0) {
                est_total_seconds = (int)((double)elapsed_seconds / evaluated * total_perms);
            }
            int remaining_seconds = est_total_seconds - elapsed_seconds;
            
            printf("Progress: %.1f%% (%d/%d) - Elapsed: %d:%02d - Est. remaining: %d:%02d\r", 
                   percent, evaluated, total_perms,
                   elapsed_seconds / 60, elapsed_seconds % 60,
                   remaining_seconds / 60, remaining_seconds % 60);
            fflush(stdout);
        }
        
    } while (num_middle_airports > 0 && next_permutation(middle_airports, num_middle_airports));
    
    printf("\nRoute calculations complete!                                          \n\n");
}

int main() {
    // Make sure we get different random results each time
    srand(time(NULL));
    
    // Show our adorable running cat animation
    display_running_cat(50, 100); // 50 frames, 100ms per frame
    
    // Welcome the user
    clear_screen();
    display_welcome();
    
    // Load our airport and route data (quietly)
    int airports_loaded = load_airports("data/final_airports.csv");
    if (airports_loaded == 0) {
        fprintf(stderr, "Failed to load airports\n");
        return 1;
    }
    
    int routes_loaded = load_routes("data/routes_final.csv");
    if (routes_loaded == 0) {
        fprintf(stderr, "Failed to load routes\n");
        return 1;
    }
    
    // Ask the user what kind of trip they want
    int num_continents, countries_per_continent;
    get_user_preferences(&num_continents, &countries_per_continent);
    
    // What matters most to them?
    OptimizeMode mode = get_optimization_mode();
    
    // Create their dream itinerary
    Itinerary itinerary;
    build_itinerary(&itinerary, num_continents, countries_per_continent);
    
    // Find the best ways to travel the itinerary
    PathResult top_paths[TOP_PATHS_COUNT];
    int top_count = 0;
    
    find_optimal_paths(&itinerary, mode, top_paths, &top_count);
    
    // Show the best options
    print_top_paths(top_paths, top_count, mode);

    // Let them know about how layovers work
    printf("\nNote: Many airports in the itinerary don't have direct flights between them.\n");
    printf("The system automatically adds layover airports where necessary.\n");
    
    return 0;
}

