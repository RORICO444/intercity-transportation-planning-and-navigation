#include "connectivity.h"
#include "file_io.h"

#include <iostream>
#include <memory>
#include <string>

int main(int argc, char* argv[]) {
    const std::string action = argc > 1 ? argv[1] : "";
    if (!(action == "cities" && argc == 2) &&
        !((action == "shortest-path" || action == "connectivity") && argc == 5)) {
        std::cerr << "用法：transit_cli cities 或 transit_cli <查询类型> <起点> <终点> <方式掩码>\n";
        return 1;
    }

    std::unique_ptr<Graph> graph(loadGraph("data/cities.txt", "data/edges.txt"));
    if (!graph) {
        return 1;
    }

    if (action == "cities") {
        // 图中的城市编号从 0 开始，输出顺序就是编号顺序。
        for (int cityId = 0; cityId < graph->getCityCount(); ++cityId) {
            std::cout << graph->getCityName(cityId) << '\n';
        }
        return 0;
    }

    const int startId = std::stoi(argv[2]);
    const int endId = std::stoi(argv[3]);
    const int modeMask = std::stoi(argv[4]);
    if (action == "connectivity") {
        std::cout << (isConnected(*graph, startId, endId, modeMask) ? "1" : "0") << '\n';
        return 0;
    }

    const ShortestPathResult path = shortestPath(*graph, startId, endId, modeMask);
    // 第一行是费用或失败标记，第二行是路线或失败原因。
    if (path.success) {
        std::cout << path.totalCost << '\n' << path.routeText << '\n';
    } else {
        std::cout << "-1\n" << path.errorMessage << '\n';
    }
}
