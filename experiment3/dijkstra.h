#ifndef EXPERIMENT3_DIJKSTRA_H
#define EXPERIMENT3_DIJKSTRA_H

#include "graph.h"

#include <string>

const int ROAD_MODE_MASK = 1;
const int RAILWAY_MODE_MASK = 2;
const int AIR_MODE_MASK = 4;
const int ALL_MODE_MASK = ROAD_MODE_MASK | RAILWAY_MODE_MASK | AIR_MODE_MASK;

struct ShortestPathResult {
    bool success;
    int totalCost;
    std::string routeText;
    std::string errorMessage;
};

bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int& minWeight,
    PreInfo preInfo[]
);

bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int modeMask,
    int& minWeight,
    PreInfo preInfo[]
);

ShortestPathResult shortestPath(
    const Graph& graph,
    int startId,
    int endId,
    int modeMask
);

#endif
