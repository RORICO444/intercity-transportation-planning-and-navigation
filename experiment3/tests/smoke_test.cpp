#include "dijkstra.h"
#include "file_io.h"

#include <cstdio>

int main() {
    Graph* graph = loadGraph(
        "experiment3/data/cities.txt",
        "experiment3/data/edges.txt");
    if (graph == nullptr) {
        std::printf("SMOKE TEST FAILED: load graph\n");
        return 1;
    }
    std::printf("city count: %d\n", graph->getCityCount());

    int beijing = graph->findCity("北京");
    int guangzhou = graph->findCity("广州");
    ShortestPathResult result = shortestPath(*graph, beijing, guangzhou, ALL_MODE_MASK);
    std::printf(
        "beijing -> guangzhou: success=%d cost=%d route=%s\n",
        result.success ? 1 : 0,
        result.totalCost,
        result.routeText.c_str());

    int harbin = graph->findCity("哈尔滨");
    ShortestPathResult missing = shortestPath(*graph, harbin, beijing, ALL_MODE_MASK);
    std::printf(
        "harbin -> beijing: success=%d message=%s\n",
        missing.success ? 1 : 0,
        missing.errorMessage.c_str());

    ShortestPathResult sameCity = shortestPath(*graph, beijing, beijing, ALL_MODE_MASK);
    std::printf(
        "beijing -> beijing: success=%d cost=%d\n",
        sameCity.success ? 1 : 0,
        sameCity.totalCost);

    bool passed = result.success && result.totalCost > 0 && !result.routeText.empty() &&
        !missing.success && sameCity.success && sameCity.totalCost == 0;

    delete graph;
    std::printf(passed ? "SMOKE TEST PASSED\n" : "SMOKE TEST FAILED\n");
    return passed ? 0 : 1;
}
