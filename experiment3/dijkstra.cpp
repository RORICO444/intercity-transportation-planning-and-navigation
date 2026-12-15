#include "dijkstra.h"
#include "min_heap.h"

namespace {

bool isValidModeMask(int modeMask) {
    return (modeMask & ALL_MODE_MASK) != 0 &&
        (modeMask & ~ALL_MODE_MASK) == 0;
}

bool isRouteAvailable(int weight) {
    return weight >= 0 && weight < INF;
}

bool findLightestRoute(
    const Graph& graph,
    int from,
    int to,
    int modeMask,
    int& lightestWeight,
    TransportMode& lightestMode
) {
    const TransportMode modes[] = {
        TransportMode::ROAD,
        TransportMode::RAILWAY,
        TransportMode::AIR
    };
    const int modeMasks[] = {
        ROAD_MODE_MASK,
        RAILWAY_MODE_MASK,
        AIR_MODE_MASK
    };

    lightestWeight = INF;
    lightestMode = TransportMode::NONE;
    for (int i = 0; i < 3; ++i) {
        if ((modeMask & modeMasks[i]) == 0) {
            continue;
        }
        int weight = graph.getActiveWeight(from, to, modes[i]);
        if (isRouteAvailable(weight) && weight < lightestWeight) {
            lightestWeight = weight;
            lightestMode = modes[i];
        }
    }
    return lightestMode != TransportMode::NONE;
}

}

bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int modeMask,
    int& minWeight,
    PreInfo preInfo[]
) {
    minWeight = INF;
    int cityCount = graph.getCityCount();
    if (preInfo == nullptr || !graph.isValidCity(start) ||
        !graph.isValidCity(end) || !isValidModeMask(modeMask)) {
        return false;
    }

    for (int i = 0; i < cityCount; ++i) {
        preInfo[i].preVex = -1;
        preInfo[i].transportMode = TransportMode::NONE;
    }

    if (start == end) {
        minWeight = 0;
        return true;
    }

    int* distances = new int[cityCount];
    bool* visited = new bool[cityCount];
    for (int i = 0; i < cityCount; ++i) {
        distances[i] = INF;
        visited[i] = false;
    }
    distances[start] = 0;

    int heapCapacity = cityCount;
    if (cityCount > 1 && cityCount <= 46340) {
        heapCapacity = cityCount * cityCount;
    }
    MinHeap candidateHeap(heapCapacity);
    bool heapReady = candidateHeap.heapPush(start, 0);

    bool reachable = false;
    while (heapReady && !candidateHeap.heapEmpty()) {
        int current = -1;
        int currentDistance = INF;
        if (!candidateHeap.heapPop(current, currentDistance)) {
            break;
        }
        if (current < 0 || current >= cityCount ||
            visited[current] || currentDistance != distances[current]) {
            continue;
        }

        visited[current] = true;
        if (current == end) {
            minWeight = distances[current];
            reachable = true;
            break;
        }

        for (int next = 0; next < cityCount; ++next) {
            if (visited[next]) {
                continue;
            }
            int routeWeight;
            TransportMode transportMode;
            if (!findLightestRoute(
                    graph,
                    current,
                    next,
                    modeMask,
                    routeWeight,
                    transportMode)) {
                continue;
            }
            if (distances[current] > INF - routeWeight) {
                continue;
            }
            int candidateWeight = distances[current] + routeWeight;
            if (candidateWeight < distances[next]) {
                distances[next] = candidateWeight;
                preInfo[next].preVex = current;
                preInfo[next].transportMode = transportMode;
                if (!candidateHeap.heapPush(next, candidateWeight)) {
                    heapReady = false;
                    break;
                }
            }
        }
    }

    delete[] distances;
    delete[] visited;
    return heapReady && reachable;
}

bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int& minWeight,
    PreInfo preInfo[]
) {
    return dijkstra(graph, start, end, ALL_MODE_MASK, minWeight, preInfo);
}
