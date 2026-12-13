#include "connectivity.h"

#include <memory>

namespace {

bool hasAllowedRoute(const Graph& graph, int from, int to, int modeMask) {
    const TransportMode modes[] = {
        TransportMode::ROAD,
        TransportMode::RAILWAY,
        TransportMode::AIR
    };
    const int masks[] = {ROAD_MODE_MASK, RAILWAY_MODE_MASK, AIR_MODE_MASK};

    for (int i = 0; i < 3; ++i) {
        if ((modeMask & masks[i]) != 0) {
            const int cost = graph.getCost(from, to, modes[i]);
            if (cost >= 0 && cost < INF) {
                return true;
            }
        }
    }
    return false;
}

}

bool isConnected(const Graph& graph, int startId, int endId, int modeMask) {
    const int cityCount = graph.getCityCount();
    if (startId < 0 || startId >= cityCount || endId < 0 || endId >= cityCount ||
        modeMask == 0 || (modeMask & ~ALL_MODE_MASK) != 0) {
        return false;
    }
    if (startId == endId) {
        return true;
    }

    std::unique_ptr<bool[]> visited(new bool[cityCount]());
    std::unique_ptr<int[]> queue(new int[cityCount]);
    int head = 0;
    int tail = 0;
    visited[startId] = true;
    queue[tail++] = startId;

    // Mark cities when enqueuing so each city uses at most one queue slot.
    while (head < tail) {
        const int current = queue[head++];
        for (int next = 0; next < cityCount; ++next) {
            if (visited[next] || !hasAllowedRoute(graph, current, next, modeMask)) {
                continue;
            }
            if (next == endId) {
                return true;
            }
            visited[next] = true;
            queue[tail++] = next;
        }
    }
    return false;
}
