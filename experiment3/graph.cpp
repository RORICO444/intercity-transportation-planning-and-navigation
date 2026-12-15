#include "graph.h"

namespace {

EdgeWeight** createMatrix(int capacity) {
    EdgeWeight** matrix = new EdgeWeight*[capacity];
    for (int row = 0; row < capacity; ++row) {
        matrix[row] = new EdgeWeight[capacity];
        for (int column = 0; column < capacity; ++column) {
            for (int metricIndex = 0; metricIndex < METRIC_COUNT; ++metricIndex) {
                matrix[row][column].value[metricIndex] = INF;
            }
        }
    }
    return matrix;
}

void releaseMatrix(EdgeWeight** matrix, int capacity) {
    if (matrix == nullptr) {
        return;
    }
    for (int row = 0; row < capacity; ++row) {
        delete[] matrix[row];
    }
    delete[] matrix;
}

int toModeIndex(TransportMode mode) {
    if (mode == TransportMode::ROAD) {
        return 0;
    }
    if (mode == TransportMode::RAILWAY) {
        return 1;
    }
    if (mode == TransportMode::AIR) {
        return 2;
    }
    return -1;
}

int toMetricIndex(WeightMetric metric) {
    if (metric == WeightMetric::COST) {
        return 0;
    }
    if (metric == WeightMetric::TIME) {
        return 1;
    }
    return -1;
}

bool isValidRouteValue(int value) {
    return value >= 0 && value < INF;
}

}

Graph::Graph(int capacity) {
    this->capacity = capacity < 1 ? 1 : capacity;
    size = 0;
    activeMetric = WeightMetric::COST;
    city = new std::string[this->capacity];
    graphRoad = createMatrix(this->capacity);
    graphRailway = createMatrix(this->capacity);
    graphAir = createMatrix(this->capacity);
}

Graph::~Graph() {
    releaseMatrix(graphRoad, capacity);
    releaseMatrix(graphRailway, capacity);
    releaseMatrix(graphAir, capacity);
    delete[] city;
}

int Graph::addCity(const std::string& cityName) {
    if (cityName.empty() || size >= capacity) {
        return -1;
    }
    city[size] = cityName;
    ++size;
    return size - 1;
}

bool Graph::addRoute(int from, int to, TransportMode mode, int cost) {
    return addRouteWithMetric(from, to, mode, WeightMetric::COST, cost);
}

bool Graph::addRouteWithMetric(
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
    EdgeWeight** matrix = modeIndex == 0 ? graphRoad : (modeIndex == 1 ? graphRailway : graphAir);
    matrix[from][to].value[metricIndex] = value;
    return true;
}

int Graph::findCity(const std::string& cityName) const {
    for (int index = 0; index < size; ++index) {
        if (city[index] == cityName) {
            return index;
        }
    }
    return -1;
}

int Graph::findCities(const std::string& cityName, int* ids, int capacity) const {
    if (ids == nullptr || capacity <= 0) {
        return 0;
    }
    int written = 0;
    for (int index = 0; index < size && written < capacity; ++index) {
        if (city[index] == cityName) {
            ids[written] = index;
            ++written;
        }
    }
    return written;
}

int Graph::getCityCount() const {
    return size;
}

bool Graph::isValidCity(int cityId) const {
    return cityId >= 0 && cityId < size;
}

std::string Graph::getCityName(int cityId) const {
    if (!isValidCity(cityId)) {
        return std::string();
    }
    return city[cityId];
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
    EdgeWeight** matrix = modeIndex == 0 ? graphRoad : (modeIndex == 1 ? graphRailway : graphAir);
    return matrix[from][to].value[metricIndex];
}

int Graph::getCost(int from, int to, TransportMode mode) const {
    return getWeight(from, to, mode, WeightMetric::COST);
}

int Graph::getActiveWeight(int from, int to, TransportMode mode) const {
    return getWeight(from, to, mode, activeMetric);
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

int Graph::getEdgeCount() const {
    int count = 0;
    for (int from = 0; from < size; ++from) {
        for (int to = 0; to < size; ++to) {
            for (int modeIndex = 0; modeIndex < 3; ++modeIndex) {
                EdgeWeight** matrix = modeIndex == 0 ? graphRoad : (modeIndex == 1 ? graphRailway : graphAir);
                if (matrix[from][to].value[0] != INF) {
                    ++count;
                }
            }
        }
    }
    return count;
}

int Graph::getEdgeList(GraphEdge* edges, int capacity) const {
    if (edges == nullptr || capacity <= 0) {
        return 0;
    }
    const TransportMode modes[3] = {
        TransportMode::ROAD,
        TransportMode::RAILWAY,
        TransportMode::AIR
    };
    int written = 0;
    for (int from = 0; from < size && written < capacity; ++from) {
        for (int to = 0; to < size && written < capacity; ++to) {
            for (int modeIndex = 0; modeIndex < 3 && written < capacity; ++modeIndex) {
                EdgeWeight** matrix = modeIndex == 0 ? graphRoad : (modeIndex == 1 ? graphRailway : graphAir);
                if (matrix[from][to].value[0] == INF) {
                    continue;
                }
                edges[written].from = from;
                edges[written].to = to;
                edges[written].mode = modes[modeIndex];
                edges[written].cost = matrix[from][to].value[toMetricIndex(WeightMetric::COST)];
                edges[written].time = matrix[from][to].value[toMetricIndex(WeightMetric::TIME)];
                ++written;
            }
        }
    }
    return written;
}
