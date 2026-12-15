#include "path.h"

#include <sstream>

namespace {

struct PathStep {
    int cityId;
    TransportMode transportMode;
};

class PathStack {
public:
    explicit PathStack(int capacity)
        : capacity(capacity), size(0), steps(new PathStep[capacity]) {
    }

    ~PathStack() {
        delete[] steps;
    }

    bool push(int cityId, TransportMode transportMode) {
        if (size >= capacity) {
            return false;
        }
        steps[size].cityId = cityId;
        steps[size].transportMode = transportMode;
        ++size;
        return true;
    }

    bool pop(PathStep& step) {
        if (size == 0) {
            return false;
        }
        --size;
        step = steps[size];
        return true;
    }

private:
    PathStack(const PathStack&) = delete;
    PathStack& operator=(const PathStack&) = delete;

    int capacity;
    int size;
    PathStep* steps;
};

bool isValidCityId(const Graph& graph, int cityId) {
    return cityId >= 0 && cityId < graph.getCityCount();
}

bool isRouteAvailable(int weight) {
    return weight >= 0 && weight < INF;
}

const char* getTransportModeName(TransportMode transportMode) {
    switch (transportMode) {
        case TransportMode::ROAD:
            return "公路";
        case TransportMode::RAILWAY:
            return "铁路";
        case TransportMode::AIR:
            return "航空";
        case TransportMode::NONE:
            return "无路线";
    }
    return "无路线";
}

}

bool buildRouteText(
    const Graph& graph,
    int start,
    int end,
    const PreInfo preInfo[],
    std::string& routeText
) {
    if (preInfo == nullptr) {
        return false;
    }

    int cityCount = graph.getCityCount();
    PathStack pathStack(cityCount);
    int current = end;
    int pathLength = 0;
    while (current != start) {
        if (!isValidCityId(graph, current) || pathLength >= cityCount) {
            return false;
        }
        int previous = preInfo[current].preVex;
        TransportMode transportMode = preInfo[current].transportMode;
        if (!isValidCityId(graph, previous) ||
            transportMode == TransportMode::NONE) {
            return false;
        }
        if (!pathStack.push(current, transportMode)) {
            return false;
        }
        current = previous;
        ++pathLength;
    }

    if (!pathStack.push(start, TransportMode::NONE)) {
        return false;
    }

    PathStep step;
    if (!pathStack.pop(step) || step.cityId != start) {
        return false;
    }

    std::ostringstream route;
    route << graph.getCityName(start);
    const char* weightUnit = graph.getActiveMetric() == WeightMetric::TIME
        ? "分钟"
        : "元";
    int previous = start;
    while (pathStack.pop(step)) {
        int weight = graph.getActiveWeight(previous, step.cityId, step.transportMode);
        if (!isRouteAvailable(weight)) {
            return false;
        }
        route << " --" << getTransportModeName(step.transportMode)
            << "（" << weight << weightUnit << "）--> "
            << graph.getCityName(step.cityId);
        previous = step.cityId;
    }

    if (previous != end) {
        return false;
    }
    routeText = route.str();
    return true;
}
