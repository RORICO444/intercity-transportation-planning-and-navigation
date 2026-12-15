#ifndef EXPERIMENT3_GRAPH_H
#define EXPERIMENT3_GRAPH_H

#include "types.h"

#include <string>

struct GraphEdge {
    int from;
    int to;
    TransportMode mode;
    int cost;
    int time;
};

class Graph {
public:
    explicit Graph(int capacity);
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int addCity(const std::string& cityName);
    bool addRoute(int from, int to, TransportMode mode, int cost);
    bool addRouteWithMetric(
        int from,
        int to,
        TransportMode mode,
        WeightMetric metric,
        int value
    );

    int findCity(const std::string& cityName) const;
    int findCities(const std::string& cityName, int* ids, int capacity) const;
    int getCityCount() const;
    bool isValidCity(int cityId) const;
    std::string getCityName(int cityId) const;

    int getCost(int from, int to, TransportMode mode) const;
    int getWeight(
        int from,
        int to,
        TransportMode mode,
        WeightMetric metric
    ) const;
    int getActiveWeight(int from, int to, TransportMode mode) const;
    void setActiveMetric(WeightMetric metric);
    WeightMetric getActiveMetric() const;

    int getEdgeCount() const;
    int getEdgeList(GraphEdge* edges, int capacity) const;

private:
    EdgeWeight** graphRoad;
    EdgeWeight** graphRailway;
    EdgeWeight** graphAir;
    std::string* city;
    int size;
    int capacity;
    WeightMetric activeMetric;
};

#endif
