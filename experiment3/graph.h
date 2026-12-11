#ifndef EXPERIMENT3_GRAPH_H
#define EXPERIMENT3_GRAPH_H

#include "types.h"

#include <string>

class Graph {
public:
    explicit Graph(int capacity);
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int addCity(const std::string& cityName);
    bool addRoute(int from, int to, TransportMode mode, int cost);

    int findCity(const std::string& cityName) const;
    int getCityCount() const;
    bool isValidCity(int cityId) const;
    std::string getCityName(int cityId) const;
    int getCost(int from, int to, TransportMode mode) const;

private:
    int** graphRoad;
    int** graphRailway;
    int** graphAir;
    std::string* city;
    int size;
    int capacity;
};

#endif
