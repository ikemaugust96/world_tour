#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "airport.h"

Airport airports[MAX_AIRPORTS];
int airport_count = 0;

IataIndexMap iata_map[MAX_AIRPORTS];
int iata_map_count = 0;

// Our globe-spanning list of continents
static const char* continents[] = {
    "North America", "South America", "Europe", "Africa", "Asia", "Oceania"
};
static const int continent_count = 6;

// Add a new airport to our collection
void add_airport(const char *iata, const char *city, const char *country, 
                 const char *continent, double latitude, double longitude, int route_count) {
    if (airport_count >= MAX_AIRPORTS) {
        fprintf(stderr, "Maximum airport count reached\n");
        return;
    }
    
    Airport airport;
    strncpy(airport.iata, iata, MAX_IATA_CODE - 1);
    airport.iata[MAX_IATA_CODE - 1] = '\0';
    
    strncpy(airport.city, city, MAX_CITY_NAME - 1);
    airport.city[MAX_CITY_NAME - 1] = '\0';
    
    strncpy(airport.country, country, MAX_COUNTRY_NAME - 1);
    airport.country[MAX_COUNTRY_NAME - 1] = '\0';
    
    strncpy(airport.continent, continent, MAX_CONTINENT_NAME - 1);
    airport.continent[MAX_CONTINENT_NAME - 1] = '\0';
    
    airport.latitude = latitude;
    airport.longitude = longitude;
    airport.route_count = route_count;
    
    airports[airport_count] = airport;
    
    // Keep track of the IATA code for quick lookups later
    strncpy(iata_map[iata_map_count].iata, iata, MAX_IATA_CODE - 1);
    iata_map[iata_map_count].iata[MAX_IATA_CODE - 1] = '\0';
    iata_map[iata_map_count].index = airport_count;
    iata_map_count++;
    
    airport_count++;
}

// Read in all our airports from the data file
int load_airports(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Failed to open airports file: %s\n", filename);
        return 0;
    }
    
    char line[1024];
    // First line is just headers - skip it
    fgets(line, sizeof(line), fp);
    
    while (fgets(line, sizeof(line), fp)) {
        char iata[MAX_IATA_CODE];
        char city[MAX_CITY_NAME];
        char country[MAX_COUNTRY_NAME];
        char continent[MAX_CONTINENT_NAME];
        double latitude, longitude;
        int route_count;
        
        // Parse each CSV line into our airport data
        sscanf(line, "%3[^,],%99[^,],%99[^,],%19[^,],%lf,%lf,%d", 
               iata, city, country, continent, &latitude, &longitude, &route_count);
        
        add_airport(iata, city, country, continent, latitude, longitude, route_count);
    }
    
    fclose(fp);
    return airport_count;
}

// Look up an airport by its 3-letter code
int get_airport_index(const char *iata) {
    for (int i = 0; i < iata_map_count; i++) {
        if (strcmp(iata_map[i].iata, iata) == 0) {
            return iata_map[i].index;
        }
    }
    return -1;  // Nothing found - probably a typo
}

// Pick a random airport in a specific country
int get_random_airport_by_country(const char *country) {
    int matching_airports[MAX_AIRPORTS];
    int count = 0;
    
    // Find all airports in this country
    for (int i = 0; i < airport_count; i++) {
        if (strcmp(airports[i].country, country) == 0) {
            matching_airports[count++] = i;
        }
    }
    
    if (count == 0) {
        return -1;  // No airports in this country (or we don't have data for it)
    }
    
    // Sort by connectivity (most flights first)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (airports[matching_airports[j]].route_count < 
                airports[matching_airports[j + 1]].route_count) {
                // Swap them
                int temp = matching_airports[j];
                matching_airports[j] = matching_airports[j + 1];
                matching_airports[j + 1] = temp;
            }
        }
    }
    
    // Let's favor better-connected airports, but with some randomness
    // 80% chance to pick from the busier half of airports
    int selected;
    if (count > 1 && (rand() % 100) < 80) {
        // Pick from the busier airports
        selected = matching_airports[rand() % ((count / 2) + 1)];
    } else {
        // Sometimes just pick totally randomly
        selected = matching_airports[rand() % count];
    }
    
    return selected;
}

// Find the busiest airport in a country
int get_highest_routecount_airport_by_country(const char *country) {
    int matching_airports[MAX_AIRPORTS];
    int count = 0;
    
    // Find all airports in this country
    for (int i = 0; i < airport_count; i++) {
        if (strcmp(airports[i].country, country) == 0) {
            matching_airports[count++] = i;
        }
    }
    
    if (count == 0) {
        return -1;  // No airports in this country that we know of
    }
    
    // Sort by route count (most flights first)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (airports[matching_airports[j]].route_count < 
                airports[matching_airports[j + 1]].route_count) {
                // Swap them
                int temp = matching_airports[j];
                matching_airports[j] = matching_airports[j + 1];
                matching_airports[j + 1] = temp;
            }
        }
    }
    
    // Return the #1 busiest
    return matching_airports[0];
}

// Pick a random airport in a specific continent
int get_random_airport_by_continent(const char *continent) {
    int matching_airports[MAX_AIRPORTS];
    int count = 0;
    
    // Find all airports on this continent
    for (int i = 0; i < airport_count; i++) {
        if (strcmp(airports[i].continent, continent) == 0) {
            matching_airports[count++] = i;
        }
    }
    
    if (count == 0) return -1;  // No matching airports
    
    // Just pick one at random
    int random_index = rand() % count;
    return matching_airports[random_index];
}

// Get a list of all countries on a continent
int get_countries_in_continent(const char *continent, char countries[][MAX_COUNTRY_NAME], int max_countries) {
    int count = 0;
    
    // Check each airport to build our country list
    for (int i = 0; i < airport_count && count < max_countries; i++) {
        if (strcmp(airports[i].continent, continent) == 0) {
            // Make sure we don't add the same country twice
            int already_listed = 0;
            for (int j = 0; j < count; j++) {
                if (strcmp(countries[j], airports[i].country) == 0) {
                    already_listed = 1;
                    break;
                }
            }
            
            // New country found! Add it to our list
            if (!already_listed) {
                strncpy(countries[count], airports[i].country, MAX_COUNTRY_NAME - 1);
                countries[count][MAX_COUNTRY_NAME - 1] = '\0';
                count++;
            }
        }
    }
    
    return count;
}

// How many continents do we have?
int get_continent_count() {
    return continent_count;
}

// Get the name of a continent by its index
const char* get_continent_name(int index) {
    if (index >= 0 && index < continent_count) {
        return continents[index];
    }
    return NULL;
}

// Show details about an airport
void print_airport(int airport_index) {
    if (airport_index < 0 || airport_index >= airport_count) {
        return;
    }
    
    Airport *a = &airports[airport_index];
    printf("%s (%s, %s, %s)\n", 
           a->iata, a->city, a->country, a->continent);
}