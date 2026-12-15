#include "dijkstra.h"
#include "path.h"

namespace {

bool isValidModeMask(int modeMask) {
    return (modeMask & ALL_MODE_MASK) != 0 &&
        (modeMask & ~ALL_MODE_MASK) == 0;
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

ShortestPathResult shortestPath(
    const Graph& graph,
    int startId,
    int endId,
    int modeMask
) {
    if (!graph.isValidCity(startId) || !graph.isValidCity(endId)) {
        return createFailureResult("起点或终点城市编号无效");
    }
    if (!isValidModeMask(modeMask)) {
        return createFailureResult("交通方式筛选值无效");
    }

    int cityCount = graph.getCityCount();
    PreInfo* preInfo = new PreInfo[cityCount];
    int totalWeight;
    bool reachable = dijkstra(
        graph,
        startId,
        endId,
        modeMask,
        totalWeight,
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

    result.totalCost = totalWeight;
    result.errorMessage = "";
    return result;
}
