#ifndef AIRPORT_H
#define AIRPORT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_IATA_CODE 4
#define MAX_CITY_NAME 100
#define MAX_COUNTRY_NAME 100
#define MAX_CONTINENT_NAME 20
#define MAX_AIRPORTS 500
#define MAX_COUNTRIES_PER_CONTINENT 100

typedef struct {
    char iata[MAX_IATA_CODE];
    char city[MAX_CITY_NAME];
    char country[MAX_COUNTRY_NAME];
    char continent[MAX_CONTINENT_NAME];
    double latitude;
    double longitude;
    int route_count;
} Airport;

extern Airport airports[MAX_AIRPORTS];
extern int airport_count;

// Initialize IATA -> index mapping
typedef struct {
    char iata[MAX_IATA_CODE];
    int index;
} IataIndexMap;

extern IataIndexMap iata_map[MAX_AIRPORTS];
extern int iata_map_count;

// Load airports from CSV file
int load_airports(const char *filename);

// Add airport to the array
void add_airport(const char *iata, const char *city, const char *country, 
                 const char *continent, double latitude, double longitude, int route_count);

// Get airport index by IATA code
int get_airport_index(const char *iata);

// Get random airport from a specific country
int get_random_airport_by_country(const char *country);

// Get the airport with highest route count from a specific country
int get_highest_routecount_airport_by_country(const char *country);

// Get random airport from a specific continent
int get_random_airport_by_continent(const char *continent);

// Get a list of all countries in a continent
int get_countries_in_continent(const char *continent, char countries[][MAX_COUNTRY_NAME], int max_countries);

// Get number of continents
int get_continent_count();

// Get continent name by index
const char* get_continent_name(int index);

// Print airport info
void print_airport(int airport_index);

#endif