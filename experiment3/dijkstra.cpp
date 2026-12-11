#include "dijkstra.h"
#include "min_heap.h"
#include "path.h"

namespace {

bool isValidCityId(const Graph& graph, int cityId) {
    return cityId >= 0 && cityId < graph.getCityCount();
}

bool isValidModeMask(int modeMask) {
    return (modeMask & ALL_MODE_MASK) != 0 &&
        (modeMask & ~ALL_MODE_MASK) == 0;
}

bool isRouteAvailable(int cost) {
    return cost >= 0 && cost < INF;
}

bool findCheapestRoute(
    const Graph& graph,
    int from,
    int to,
    int modeMask,
    int& cheapestCost,
    TransportMode& cheapestMode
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

    cheapestCost = INF;
    cheapestMode = TransportMode::NONE;
    for (int i = 0; i < 3; ++i) {
        if ((modeMask & modeMasks[i]) == 0) {
            continue;
        }
        int cost = graph.getCost(from, to, modes[i]);
        if (isRouteAvailable(cost) && cost < cheapestCost) {
            cheapestCost = cost;
            cheapestMode = modes[i];
        }
    }
    return cheapestMode != TransportMode::NONE;
}

ShortestPathResult createFailureResult(const std::string& errorMessage) {
    ShortestPathResult result;
    result.success = false;
    result.totalCost = INF;
    result.routeText = "";
    result.errorMessage = errorMessage;
    return result;
}

}

bool dijkstra(
    const Graph& graph,
    int start,
    int end,
    int modeMask,
    int& minCost,
    PreInfo preInfo[]
) {
    minCost = INF;
    int cityCount = graph.getCityCount();
    if (preInfo == nullptr || !isValidCityId(graph, start) ||
        !isValidCityId(graph, end) || !isValidModeMask(modeMask)) {
        return false;
    }

    for (int i = 0; i < cityCount; ++i) {
        preInfo[i].preVex = -1;
        preInfo[i].transportMode = TransportMode::NONE;
    }

    if (start == end) {
        minCost = 0;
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
            minCost = distances[current];
            reachable = true;
            break;
        }

        for (int next = 0; next < cityCount; ++next) {
            if (visited[next]) {
                continue;
            }
            int routeCost;
            TransportMode transportMode;
            if (!findCheapestRoute(
                    graph,
                    current,
                    next,
                    modeMask,
                    routeCost,
                    transportMode)) {
                continue;
            }
            if (distances[current] > INF - routeCost) {
                continue;
            }
            int candidateCost = distances[current] + routeCost;
            if (candidateCost < distances[next]) {
                distances[next] = candidateCost;
                preInfo[next].preVex = current;
                preInfo[next].transportMode = transportMode;
                if (!candidateHeap.heapPush(next, candidateCost)) {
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
    int& minCost,
    PreInfo preInfo[]
) {
    return dijkstra(graph, start, end, ALL_MODE_MASK, minCost, preInfo);
}

ShortestPathResult shortestPath(
    const Graph& graph,
    int startId,
    int endId,
    int modeMask
) {
    if (!isValidCityId(graph, startId) || !isValidCityId(graph, endId)) {
        return createFailureResult("起点或终点城市编号无效");
    }
    if (!isValidModeMask(modeMask)) {
        return createFailureResult("交通方式筛选值无效");
    }

    int cityCount = graph.getCityCount();
    PreInfo* preInfo = new PreInfo[cityCount];
    int totalCost;
    bool reachable = dijkstra(
        graph,
        startId,
        endId,
        modeMask,
        totalCost,
        preInfo
    );
    if (!reachable) {
        delete[] preInfo;
        return createFailureResult("没有符合筛选条件的可达路线");
    }

    ShortestPathResult result;
    result.success = buildRouteText(
        graph,
        startId,
        endId,
        preInfo,
        result.routeText
    );
    delete[] preInfo;
    if (!result.success) {
        return createFailureResult("路线还原失败");
    }

    result.totalCost = totalCost;
    result.errorMessage = "";
    return result;
}
