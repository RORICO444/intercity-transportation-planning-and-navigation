#include "graph.h"

namespace {

int** createMatrix(int capacity) {
    int** matrix = new int*[capacity];
    for (int row = 0; row < capacity; ++row) {
        matrix[row] = new int[capacity];
        for (int column = 0; column < capacity; ++column) {
            matrix[row][column] = INF;
        }
    }
    return matrix;
}

void releaseMatrix(int** matrix, int capacity) {
    if (matrix == nullptr) {
        return;
    }
    for (int row = 0; row < capacity; ++row) {
        delete[] matrix[row];
    }
    delete[] matrix;
}

}

Graph::Graph(int capacity) {
    this->capacity = capacity < 1 ? 1 : capacity;
    size = 0;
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
    if (!isValidCity(from) || !isValidCity(to)) {
        return false;
    }
    if (cost < 0 || cost >= INF) {
        return false;
    }
    if (mode == TransportMode::ROAD) {
        graphRoad[from][to] = cost;
    } else if (mode == TransportMode::RAILWAY) {
        graphRailway[from][to] = cost;
    } else if (mode == TransportMode::AIR) {
        graphAir[from][to] = cost;
    } else {
        return false;
    }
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

int Graph::getCost(int from, int to, TransportMode mode) const {
    if (!isValidCity(from) || !isValidCity(to)) {
        return INF;
    }
    if (mode == TransportMode::ROAD) {
        return graphRoad[from][to];
    }
    if (mode == TransportMode::RAILWAY) {
        return graphRailway[from][to];
    }
    if (mode == TransportMode::AIR) {
        return graphAir[from][to];
    }
    return INF;
}
