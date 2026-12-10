#include "city_hash_table.h"
#include "dijkstra.h"
#include "file_io.h"
#include "graph.h"
#include "types.h"

#include <cstdio>
#include <string>

namespace {

int checkCount = 0;
int failureCount = 0;

void expect(bool condition, const std::string& caseName) {
    ++checkCount;
    if (!condition) {
        ++failureCount;
        std::printf("[FAIL] %s\n", caseName.c_str());
    }
}

void writeTextFile(const std::string& path, const std::string& content) {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) {
        return;
    }
    std::fwrite(content.data(), 1, content.size(), file);
    std::fclose(file);
}

void testCityHashTable() {
    CityHashTable table(17);
    const int firstBatch = 500;
    for (int index = 0; index < firstBatch; ++index) {
        std::string cityName = "城市" + std::to_string(index);
        expect(table.insert(cityName, index), "hash insert " + cityName);
    }
    for (int index = 0; index < firstBatch; ++index) {
        std::string cityName = "城市" + std::to_string(index);
        expect(table.find(cityName) == index, "hash find " + cityName);
    }
    expect(!table.insert("城市0", 9999), "hash duplicate rejected");
    expect(table.find("城市0") == 0, "hash duplicate keeps original id");
    expect(table.getSize() == firstBatch, "hash size after first batch");

    const int secondBatch = 2500;
    for (int index = firstBatch; index < secondBatch; ++index) {
        std::string cityName = "城市" + std::to_string(index);
        table.insert(cityName, index);
    }
    bool allFound = true;
    for (int index = 0; index < secondBatch; ++index) {
        if (table.find("城市" + std::to_string(index)) != index) {
            allFound = false;
            break;
        }
    }
    expect(allFound, "hash find after rehash");
    expect(table.getCapacity() > 17, "hash capacity grew");
    expect(table.remove("城市1"), "hash remove existing");
    expect(table.find("城市1") == -1, "hash find removed");
    expect(!table.remove("不存在的城市"), "hash remove missing");
}

void testGraph() {
    Graph graph(2);
    for (int index = 0; index < 64; ++index) {
        std::string cityName = "城市" + std::to_string(index);
        expect(graph.addCity(cityName) == index, "graph addCity id");
    }
    expect(graph.getCityCapacity() >= 64, "graph capacity grew");
    expect(graph.addCity("城市0") == 0, "graph addCity duplicate idempotent");
    expect(graph.getCityCount() == 64, "graph city count");

    int from = graph.getCityId("城市0");
    int to = graph.getCityId("城市1");
    expect(from == 0 && to == 1, "graph getCityId");
    expect(graph.getCityName(0) == "城市0", "graph getCityName");
    expect(graph.getCityName(999).empty(), "graph getCityName invalid");

    expect(graph.addRoute(from, to, TransportMode::ROAD, 100), "graph add road");
    expect(graph.addRouteByMetric(from, to, TransportMode::RAILWAY, WeightMetric::COST, 80),
        "graph add railway cost");
    expect(graph.addRouteByMetric(from, to, TransportMode::RAILWAY, WeightMetric::TIME, 45),
        "graph add railway time");
    expect(!graph.addRoute(from, to, TransportMode::ROAD, 100), "graph duplicate route rejected");
    expect(!graph.addRoute(from, to, TransportMode::NONE, 10), "graph none mode rejected");
    expect(!graph.addRoute(from, to, TransportMode::AIR, -1), "graph negative cost rejected");
    expect(!graph.addRoute(-1, to, TransportMode::AIR, 10), "graph invalid city rejected");

    expect(graph.getWeight(from, to, TransportMode::ROAD, WeightMetric::COST) == 100,
        "graph weight road cost");
    expect(graph.getWeight(from, to, TransportMode::AIR, WeightMetric::COST) == INF,
        "graph weight missing route is INF");
    expect(graph.getCost(from, to, TransportMode::RAILWAY) == 80,
        "graph getCost uses active metric cost");
    graph.setActiveMetric(WeightMetric::TIME);
    expect(graph.getCost(from, to, TransportMode::RAILWAY) == 45,
        "graph getCost uses active metric time");
    graph.setActiveMetric(WeightMetric::COST);
    expect(graph.removeRoute(from, to, TransportMode::ROAD), "graph remove route");
    expect(graph.getCost(from, to, TransportMode::ROAD) == INF, "graph removed route is INF");
}

void testListAllCityNames() {
    Graph graph(4);
    graph.addCity("北京");
    graph.addCity("上海");
    graph.addCity("广州");
    std::string names[2];
    expect(graph.listAllCityNames(names, 2) == 2, "list capacity smaller than count");
    expect(names[0] == "北京" && names[1] == "上海", "list keeps city order");
    std::string allNames[8];
    expect(graph.listAllCityNames(allNames, 8) == 3, "list all city names");
    expect(graph.listAllCityNames(nullptr, 8) == 0, "list null output");
    expect(graph.listAllCityNames(allNames, 0) == 0, "list zero capacity");
}

void testFileLoading() {
    Graph graph(4);
    LoadResult result = initGraphFromFile(
        "experiment3/data/cities.txt",
        "experiment3/data/edges.txt",
        graph);
    expect(result.ok, "file load success");
    expect(graph.getCityCount() == 22, "file load city count");
    expect(graph.getCityId("北京") == 0, "file load beijing id");
    int beijing = graph.getCityId("北京");
    int tianjin = graph.getCityId("天津");
    expect(graph.getCost(beijing, tianjin, TransportMode::ROAD) == 120,
        "file load road cost");
    expect(graph.getCost(beijing, tianjin, TransportMode::RAILWAY) == INF,
        "file load railway absent");

    writeTextFile("tmp_test_cities.txt", "北京\n上海\n");
    writeTextFile("tmp_test_edges_missing_city.txt", "北京 上海 ROAD 100\n北京 广州 ROAD 100\n");
    Graph missingCityGraph(2);
    LoadResult missingCity = initGraphFromFile(
        "tmp_test_cities.txt",
        "tmp_test_edges_missing_city.txt",
        missingCityGraph);
    expect(!missingCity.ok && missingCity.errorLine == 2, "file load missing city line");

    writeTextFile("tmp_test_edges_duplicate.txt", "北京 上海 ROAD 100\n北京 上海 ROAD 100\n");
    Graph duplicateGraph(2);
    LoadResult duplicate = initGraphFromFile(
        "tmp_test_cities.txt",
        "tmp_test_edges_duplicate.txt",
        duplicateGraph);
    expect(!duplicate.ok && duplicate.errorLine == 2, "file load duplicate route line");

    writeTextFile("tmp_test_edges_bad_value.txt", "北京 上海 ROAD -5\n");
    Graph badValueGraph(2);
    LoadResult badValue = initGraphFromFile(
        "tmp_test_cities.txt",
        "tmp_test_edges_bad_value.txt",
        badValueGraph);
    expect(!badValue.ok && badValue.errorLine == 1, "file load bad value line");

    writeTextFile("tmp_test_edges_bad_mode.txt", "北京 上海 SHIP 100\n");
    Graph badModeGraph(2);
    LoadResult badMode = initGraphFromFile(
        "tmp_test_cities.txt",
        "tmp_test_edges_bad_mode.txt",
        badModeGraph);
    expect(!badMode.ok && badMode.errorLine == 1, "file load bad mode line");

    writeTextFile("tmp_test_edges_field_count.txt", "北京 上海 ROAD\n");
    Graph fieldGraph(2);
    LoadResult fieldCount = initGraphFromFile(
        "tmp_test_cities.txt",
        "tmp_test_edges_field_count.txt",
        fieldGraph);
    expect(!fieldCount.ok && fieldCount.errorLine == 1, "file load field count line");

    writeTextFile("tmp_test_cities_bom.txt", "\xEF\xBB\xBF北京\n上海\n");
    writeTextFile("tmp_test_edges_simple.txt", "北京 上海 ROAD 100\n");
    Graph bomGraph(2);
    LoadResult bom = initGraphFromFile(
        "tmp_test_cities_bom.txt",
        "tmp_test_edges_simple.txt",
        bomGraph);
    expect(bom.ok && bomGraph.getCityId("北京") == 0, "file load bom stripped");

    expect(!initGraphFromFile("tmp_not_exists.txt", "tmp_test_edges_simple.txt", bomGraph).ok,
        "file load missing file");
}

void testSaveAndReload() {
    Graph graph(4);
    LoadResult result = initGraphFromFile(
        "experiment3/data/cities.txt",
        "experiment3/data/edges.txt",
        graph);
    expect(result.ok, "save test source load");

    expect(saveGraphToFile("tmp_saved_cities.txt", "tmp_saved_edges.txt", graph),
        "save graph to file");

    Graph reloaded(4);
    LoadResult reloadResult = initGraphFromFile(
        "tmp_saved_cities.txt",
        "tmp_saved_edges.txt",
        reloaded);
    expect(reloadResult.ok, "reload saved graph");
    expect(reloaded.getCityCount() == graph.getCityCount(), "reload city count");
    int beijing = reloaded.getCityId("北京");
    int guangzhou = reloaded.getCityId("广州");
    expect(reloaded.getCost(beijing, guangzhou, TransportMode::ROAD) ==
            graph.getCost(beijing, guangzhou, TransportMode::ROAD),
        "reload keeps road cost");
}

void testDijkstraIntegration() {
    Graph graph(4);
    LoadResult result = initGraphFromFile(
        "experiment3/data/cities.txt",
        "experiment3/data/edges.txt",
        graph);
    expect(result.ok, "dijkstra test load");

    int beijing = graph.getCityId("北京");
    int guangzhou = graph.getCityId("广州");
    ShortestPathResult path = shortestPath(graph, beijing, guangzhou, ALL_MODE_MASK);
    expect(path.success, "dijkstra beijing to guangzhou reachable");
    expect(path.totalCost > 0 && path.totalCost < INF, "dijkstra total cost");
    expect(!path.routeText.empty(), "dijkstra route text");

    int harbin = graph.getCityId("哈尔滨");
    ShortestPathResult unreachable = shortestPath(graph, harbin, beijing, ALL_MODE_MASK);
    expect(!unreachable.success, "dijkstra isolated city unreachable");

    ShortestPathResult sameCity = shortestPath(graph, beijing, beijing, ALL_MODE_MASK);
    expect(sameCity.success && sameCity.totalCost == 0, "dijkstra same city zero cost");
}

}

int main() {
    testCityHashTable();
    testGraph();
    testListAllCityNames();
    testFileLoading();
    testSaveAndReload();
    testDijkstraIntegration();

    std::remove("tmp_test_cities.txt");
    std::remove("tmp_test_cities_bom.txt");
    std::remove("tmp_test_edges_missing_city.txt");
    std::remove("tmp_test_edges_duplicate.txt");
    std::remove("tmp_test_edges_bad_value.txt");
    std::remove("tmp_test_edges_bad_mode.txt");
    std::remove("tmp_test_edges_field_count.txt");
    std::remove("tmp_test_edges_simple.txt");
    std::remove("tmp_saved_cities.txt");
    std::remove("tmp_saved_edges.txt");

    std::printf("checks=%d failures=%d\n", checkCount, failureCount);
    if (failureCount != 0) {
        return 1;
    }
    std::printf("ALL CHECKS PASSED\n");
    return 0;
}
