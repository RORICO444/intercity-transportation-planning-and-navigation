#include "graph.h"

Graph::Graph(int initialCityCapacity) {
    cityCapacity = initialCityCapacity < 2 ? 2 : initialCityCapacity;
    cityCount = 0;
    activeMetric = WeightMetric::COST;
    cityNames = new std::string[cityCapacity];
    for (int modeIndex = 0; modeIndex < MODE_COUNT; ++modeIndex) {
        edgeTables[modeIndex] = allocateEdgeTable(cityCapacity);
    }
}

Graph::~Graph() {
    for (int modeIndex = 0; modeIndex < MODE_COUNT; ++modeIndex) {
        releaseEdgeTable(edgeTables[modeIndex], cityCapacity);
        edgeTables[modeIndex] = nullptr;
    }
    delete[] cityNames;
    cityNames = nullptr;
}

EdgeWeight** Graph::allocateEdgeTable(int size) {
    EdgeWeight** table = new EdgeWeight*[size];
    for (int row = 0; row < size; ++row) {
        table[row] = new EdgeWeight[size];
        for (int column = 0; column < size; ++column) {
            for (int metricIndex = 0; metricIndex < METRIC_COUNT; ++metricIndex) {
                table[row][column].value[metricIndex] = INF;
            }
        }
    }
    return table;
}

void Graph::releaseEdgeTable(EdgeWeight** table, int size) {
    if (table == nullptr) {
        return;
    }
    for (int row = 0; row < size; ++row) {
        delete[] table[row];
    }
    delete[] table;
}

void Graph::growCityCapacity(int newCapacity) {
    if (newCapacity <= cityCapacity) {
        return;
    }
    std::string* newCityNames = new std::string[newCapacity];
    for (int index = 0; index < cityCount; ++index) {
        newCityNames[index] = cityNames[index];
    }

    EdgeWeight** newEdgeTables[MODE_COUNT];
    for (int modeIndex = 0; modeIndex < MODE_COUNT; ++modeIndex) {
        newEdgeTables[modeIndex] = allocateEdgeTable(newCapacity);
        for (int from = 0; from < cityCount; ++from) {
            for (int to = 0; to < cityCount; ++to) {
                for (int metricIndex = 0; metricIndex < METRIC_COUNT; ++metricIndex) {
                    newEdgeTables[modeIndex][from][to].value[metricIndex] =
                        edgeTables[modeIndex][from][to].value[metricIndex];
                }
            }
        }
    }

    for (int modeIndex = 0; modeIndex < MODE_COUNT; ++modeIndex) {
        releaseEdgeTable(edgeTables[modeIndex], cityCapacity);
        edgeTables[modeIndex] = newEdgeTables[modeIndex];
    }
    delete[] cityNames;
    cityNames = newCityNames;
    cityCapacity = newCapacity;
}

int Graph::addCity(const std::string& cityName) {
    if (cityName.empty()) {
        return -1;
    }
    int existingId = cityIndex.find(cityName);
    if (existingId >= 0) {
        return existingId;
    }
    if (cityCount >= cityCapacity) {
        growCityCapacity(cityCapacity * 2);
    }
    cityNames[cityCount] = cityName;
    cityIndex.insert(cityName, cityCount);
    ++cityCount;
    return cityCount - 1;
}

int Graph::toModeIndex(TransportMode mode) {
    switch (mode) {
        case TransportMode::ROAD:
            return 0;
        case TransportMode::RAILWAY:
            return 1;
        case TransportMode::AIR:
            return 2;
        case TransportMode::NONE:
            return -1;
    }
    return -1;
}

int Graph::toMetricIndex(WeightMetric metric) {
    switch (metric) {
        case WeightMetric::COST:
            return 0;
        case WeightMetric::TIME:
            return 1;
        case WeightMetric::DISTANCE:
            return 2;
    }
    return -1;
}

bool Graph::isValidRouteValue(int value) {
    return value >= 0 && value < INF;
}

bool Graph::isValidCity(int cityId) const {
    return cityId >= 0 && cityId < cityCount;
}

bool Graph::addRoute(int from, int to, TransportMode mode, int cost) {
    return addRouteByMetric(from, to, mode, WeightMetric::COST, cost);
}

bool Graph::addRouteByMetric(
    int from,
    int to,
    TransportMode mode,
    WeightMetric metric,
    int value
) {
    if (!isValidCity(from) || !isValidCity(to)) {
        return false;
    }
    int modeIndex = toModeIndex(mode);
    int metricIndex = toMetricIndex(metric);
    if (modeIndex < 0 || metricIndex < 0) {
        return false;
    }
    if (!isValidRouteValue(value)) {
        return false;
    }
    if (edgeTables[modeIndex][from][to].value[metricIndex] != INF) {
        return false;
    }
    edgeTables[modeIndex][from][to].value[metricIndex] = value;
    return true;
}

bool Graph::removeRoute(int from, int to, TransportMode mode) {
    if (!isValidCity(from) || !isValidCity(to)) {
        return false;
    }
    int modeIndex = toModeIndex(mode);
    if (modeIndex < 0) {
        return false;
    }
    bool hadRoute = false;
    for (int metricIndex = 0; metricIndex < METRIC_COUNT; ++metricIndex) {
        if (edgeTables[modeIndex][from][to].value[metricIndex] != INF) {
            hadRoute = true;
        }
        edgeTables[modeIndex][from][to].value[metricIndex] = INF;
    }
    return hadRoute;
}

int Graph::getWeight(
    int from,
    int to,
    TransportMode mode,
    WeightMetric metric
) const {
    if (!isValidCity(from) || !isValidCity(to)) {
        return INF;
    }
    int modeIndex = toModeIndex(mode);
    int metricIndex = toMetricIndex(metric);
    if (modeIndex < 0 || metricIndex < 0) {
        return INF;
    }
    return edgeTables[modeIndex][from][to].value[metricIndex];
}

int Graph::getCost(int from, int to, TransportMode mode) const {
    return getWeight(from, to, mode, activeMetric);
}

int Graph::getCityCount() const {
    return cityCount;
}

int Graph::getCityCapacity() const {
    return cityCapacity;
}

int Graph::getCityId(const std::string& cityName) const {
    return cityIndex.find(cityName);
}

std::string Graph::getCityName(int cityId) const {
    if (!isValidCity(cityId)) {
        return std::string();
    }
    return cityNames[cityId];
}

void Graph::setActiveMetric(WeightMetric metric) {
    if (toMetricIndex(metric) < 0) {
        return;
    }
    activeMetric = metric;
}

WeightMetric Graph::getActiveMetric() const {
    return activeMetric;
}

int Graph::listAllCityNames(std::string* outputNames, int capacity) const {
    if (outputNames == nullptr || capacity <= 0) {
        return 0;
    }
    int writeCount = capacity < cityCount ? capacity : cityCount;
    for (int index = 0; index < writeCount; ++index) {
        outputNames[index] = cityNames[index];
    }
    return writeCount;
}
