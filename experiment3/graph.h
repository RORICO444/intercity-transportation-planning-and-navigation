#ifndef EXPERIMENT3_GRAPH_H
#define EXPERIMENT3_GRAPH_H

#include "city_hash_table.h"
#include "types.h"

#include <string>

struct EdgeWeight {
    int value[METRIC_COUNT];
};

class Graph {
public:
    explicit Graph(int initialCityCapacity = 16);
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int addCity(const std::string& cityName);
    bool addRoute(int from, int to, TransportMode mode, int cost);
    bool addRouteByMetric(
        int from,
        int to,
        TransportMode mode,
        WeightMetric metric,
        int value
    );
    bool removeRoute(int from, int to, TransportMode mode);

    int getCityCount() const;
    int getCityCapacity() const;
    bool isValidCity(int cityId) const;
    int getCityId(const std::string& cityName) const;
    std::string getCityName(int cityId) const;

    int getWeight(
        int from,
        int to,
        TransportMode mode,
        WeightMetric metric
    ) const;
    int getCost(int from, int to, TransportMode mode) const;

    void setActiveMetric(WeightMetric metric);
    WeightMetric getActiveMetric() const;

    int listAllCityNames(std::string* outputNames, int capacity) const;

private:
    EdgeWeight** edgeTables[MODE_COUNT];
    std::string* cityNames;
    CityHashTable cityIndex;
    int cityCount;
    int cityCapacity;
    WeightMetric activeMetric;

    void growCityCapacity(int newCapacity);
    EdgeWeight** allocateEdgeTable(int size);
    void releaseEdgeTable(EdgeWeight** table, int size);
    static int toModeIndex(TransportMode mode);
    static int toMetricIndex(WeightMetric metric);
    static bool isValidRouteValue(int value);
};

#endif
