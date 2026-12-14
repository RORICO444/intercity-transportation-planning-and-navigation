#include "dijkstra.h"
#include "file_io.h"

#include <cstdio>
#include <fstream>
#include <string>

namespace {

int checkCount = 0;
int failureCount = 0;

void check(bool condition, const char* name) {
    ++checkCount;
    if (!condition) {
        ++failureCount;
        std::printf("[FAIL] %s\n", name);
    }
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream output(path.c_str(), std::ios::binary);
    output << content;
}

void removeFile(const std::string& path) {
    std::remove(path.c_str());
}

void testLoadFailures() {
    writeFile("tmp_cities_ok.txt", "北京\n上海\n");
    writeFile("tmp_cities_empty.txt", "");
    writeFile("tmp_cities_dup.txt", "北京\n北京\n");
    writeFile("tmp_edges_dup.txt", "北京 上海 ROAD 100\n北京 上海 ROAD 100\n");
    writeFile("tmp_edges_city.txt", "北京 广州 ROAD 100\n");
    writeFile("tmp_edges_mode.txt", "北京 上海 SHIP 100\n");
    writeFile("tmp_edges_fields.txt", "北京 上海 ROAD\n");
    writeFile("tmp_edges_metric.txt", "北京 上海 ROAD SPEED 100\n");
    writeFile("tmp_edges_ok.txt", "北京 上海 ROAD 100\n北京 上海 ROAD TIME 60\n");

    check(loadGraph("tmp_cities_dup.txt", "tmp_edges_ok.txt") == nullptr, "duplicate city rejected");
    check(loadGraph("tmp_cities_ok.txt", "tmp_edges_dup.txt") == nullptr, "duplicate edge rejected");
    check(loadGraph("tmp_cities_ok.txt", "tmp_edges_city.txt") == nullptr, "undefined city rejected");
    check(loadGraph("tmp_cities_ok.txt", "tmp_edges_mode.txt") == nullptr, "unknown mode rejected");
    check(loadGraph("tmp_cities_ok.txt", "tmp_edges_fields.txt") == nullptr, "missing field rejected");
    check(loadGraph("tmp_cities_ok.txt", "tmp_edges_metric.txt") == nullptr, "unknown metric rejected");
    check(loadGraph("tmp_cities_empty.txt", "tmp_edges_ok.txt") == nullptr, "empty cities file rejected");
    check(loadGraph("tmp_cities_missing.txt", "tmp_edges_ok.txt") == nullptr, "missing cities file rejected");
    check(loadGraph("tmp_cities_ok.txt", "tmp_edges_missing.txt") == nullptr, "missing edges file rejected");

    Graph* okGraph = loadGraph("tmp_cities_ok.txt", "tmp_edges_ok.txt");
    check(okGraph != nullptr, "time line accepted");
    if (okGraph != nullptr) {
        check(okGraph->getCost(0, 1, TransportMode::ROAD) == 100, "temp graph cost");
        check(okGraph->getWeight(0, 1, TransportMode::ROAD, WeightMetric::TIME) == 60, "temp graph time");
        delete okGraph;
    }

    removeFile("tmp_cities_ok.txt");
    removeFile("tmp_cities_empty.txt");
    removeFile("tmp_cities_dup.txt");
    removeFile("tmp_edges_dup.txt");
    removeFile("tmp_edges_city.txt");
    removeFile("tmp_edges_mode.txt");
    removeFile("tmp_edges_fields.txt");
    removeFile("tmp_edges_metric.txt");
    removeFile("tmp_edges_ok.txt");
}

}

int main() {
    testLoadFailures();

    Graph direct(4);
    check(direct.addCity("北京") == 0, "direct add city");
    check(direct.addCity("北京") == -1, "direct duplicate city rejected");
    check(direct.getCityCount() == 1, "direct duplicate city not added");
    check(direct.findCity("北京") == 0, "direct find city by name");

    Graph* graph = loadGraph(
        "experiment3/data/cities.txt",
        "experiment3/data/edges.txt");
    check(graph != nullptr, "load graph");
    if (graph == nullptr) {
        std::printf("SMOKE TEST FAILED\n");
        return 1;
    }

    check(graph->getCityCount() == 22, "city count");
    check(graph->getEdgeCount() >= 50, "edge count");
    check(graph->getEdgeCount() == 118, "edge count 118");

    int beijing = graph->findCity("北京");
    int tianjin = graph->findCity("天津");
    int guangzhou = graph->findCity("广州");
    int harbin = graph->findCity("哈尔滨");
    check(beijing >= 0 && tianjin >= 0 && guangzhou >= 0 && harbin >= 0, "find city");
    check(graph->findCity("不存在") == -1, "find missing city");

    check(graph->getCost(beijing, tianjin, TransportMode::ROAD) == 120, "road cost");
    check(graph->getWeight(beijing, tianjin, TransportMode::ROAD, WeightMetric::TIME) == 72, "road time");
    check(graph->getCost(beijing, tianjin, TransportMode::RAILWAY) == 55, "railway cost");
    check(graph->getCost(beijing, tianjin, TransportMode::AIR) == INF, "missing air route is INF");
    check(graph->getCost(beijing, guangzhou, TransportMode::RAILWAY) == 860, "railway long cost");
    check(graph->getCost(beijing, guangzhou, TransportMode::AIR) == 1500, "air long cost");

    graph->setActiveMetric(WeightMetric::TIME);
    check(graph->getActiveWeight(beijing, tianjin, TransportMode::ROAD) == 72, "active weight is time");
    check(graph->getCost(beijing, tianjin, TransportMode::ROAD) == 120, "getCost stays cost");
    graph->setActiveMetric(WeightMetric::COST);
    check(graph->getActiveWeight(beijing, tianjin, TransportMode::ROAD) == 120, "active weight is cost");

    int edgeCount = graph->getEdgeCount();
    GraphEdge* edges = new GraphEdge[edgeCount];
    check(graph->getEdgeList(edges, edgeCount) == edgeCount, "edge list full");
    bool edgesValid = true;
    for (int index = 0; index < edgeCount; ++index) {
        if (!graph->isValidCity(edges[index].from) ||
            !graph->isValidCity(edges[index].to) ||
            edges[index].cost == INF) {
            edgesValid = false;
        }
    }
    check(edgesValid, "edge list entries valid");
    GraphEdge singleEdge;
    check(graph->getEdgeList(&singleEdge, 1) == 1, "edge list capacity one");
    check(graph->getEdgeList(edges, 0) == 0, "edge list zero capacity");
    check(graph->getEdgeList(nullptr, 10) == 0, "edge list null output");
    delete[] edges;

    ShortestPathResult all = shortestPath(*graph, beijing, guangzhou, ALL_MODE_MASK);
    ShortestPathResult roadOnly = shortestPath(*graph, beijing, guangzhou, ROAD_MODE_MASK);
    ShortestPathResult railOnly = shortestPath(*graph, beijing, guangzhou, RAILWAY_MODE_MASK);
    ShortestPathResult airOnly = shortestPath(*graph, beijing, guangzhou, AIR_MODE_MASK);
    check(all.success, "all modes reachable");
    check(roadOnly.success, "road only reachable");
    check(all.totalCost < roadOnly.totalCost, "mixed cheaper than road only");
    check(railOnly.success && railOnly.totalCost == 860, "rail only reachable");
    check(airOnly.success && airOnly.totalCost == 1500, "air only reachable");

    ShortestPathResult missing = shortestPath(*graph, harbin, beijing, ALL_MODE_MASK);
    check(!missing.success, "isolated city unreachable");
    ShortestPathResult sameCity = shortestPath(*graph, beijing, beijing, ALL_MODE_MASK);
    check(sameCity.success && sameCity.totalCost == 0, "same city zero cost");

    std::printf(
        "cities=%d edges=%d all=%d road=%d rail=%d air=%d\n",
        graph->getCityCount(),
        edgeCount,
        all.totalCost,
        roadOnly.totalCost,
        railOnly.totalCost,
        airOnly.totalCost);
    std::printf("route=%s\n", all.routeText.c_str());
    delete graph;

    std::printf("checks=%d failures=%d\n", checkCount, failureCount);
    if (failureCount != 0) {
        std::printf("SMOKE TEST FAILED\n");
        return 1;
    }
    std::printf("SMOKE TEST PASSED\n");
    return 0;
}
