#include "file_io.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

void stripByteOrderMark(std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

std::string cleanLine(const std::string& rawLine) {
    std::string line = rawLine;
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    std::string::size_type begin = 0;
    std::string::size_type end = line.size();
    while (begin < end && (line[begin] == ' ' || line[begin] == '\t')) {
        ++begin;
    }
    while (end > begin && (line[end - 1] == ' ' || line[end - 1] == '\t')) {
        --end;
    }
    return line.substr(begin, end - begin);
}

bool isSkippedLine(const std::string& line) {
    return line.empty() || line[0] == '#';
}

int countCities(const std::string& citiesFile, bool& opened) {
    std::ifstream input(citiesFile.c_str());
    opened = input.is_open();
    if (!opened) {
        return 0;
    }
    int count = 0;
    std::string line;
    while (std::getline(input, line)) {
        if (!isSkippedLine(cleanLine(line))) {
            ++count;
        }
    }
    return count;
}

bool parseTransportMode(const std::string& text, TransportMode& mode) {
    if (text == "ROAD") {
        mode = TransportMode::ROAD;
        return true;
    }
    if (text == "RAILWAY") {
        mode = TransportMode::RAILWAY;
        return true;
    }
    if (text == "AIR") {
        mode = TransportMode::AIR;
        return true;
    }
    return false;
}

bool parseWeightMetric(const std::string& text, WeightMetric& metric) {
    if (text == "COST") {
        metric = WeightMetric::COST;
        return true;
    }
    if (text == "TIME") {
        metric = WeightMetric::TIME;
        return true;
    }
    return false;
}

bool parseCityId(const std::string& text, int& cityId) {
    if (text.empty()) {
        return false;
    }
    long long parsed = 0;
    for (std::string::size_type index = 0; index < text.size(); ++index) {
        char character = text[index];
        if (character < '0' || character > '9') {
            return false;
        }
        parsed = parsed * 10 + (character - '0');
        if (parsed > INF) {
            return false;
        }
    }
    cityId = static_cast<int>(parsed);
    return true;
}

bool parseRouteValue(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    long long parsed = 0;
    for (std::string::size_type index = 0; index < text.size(); ++index) {
        char character = text[index];
        if (character < '0' || character > '9') {
            return false;
        }
        parsed = parsed * 10 + (character - '0');
        if (parsed >= INF) {
            return false;
        }
    }
    value = static_cast<int>(parsed);
    return true;
}

void reportError(const std::string& fileName, int lineNumber, const std::string& reason) {
    std::printf("%s第 %d 行：%s\n", fileName.c_str(), lineNumber, reason.c_str());
}

}

Graph* loadGraph(const std::string& citiesFile, const std::string& edgesFile) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    bool citiesOpened = false;
    int cityCount = countCities(citiesFile, citiesOpened);
    if (!citiesOpened) {
        std::printf("无法打开城市文件：%s\n", citiesFile.c_str());
        return nullptr;
    }
    if (cityCount == 0) {
        std::printf("城市文件中没有城市：%s\n", citiesFile.c_str());
        return nullptr;
    }

    Graph* graph = new Graph(cityCount);
    std::ifstream cityInput(citiesFile.c_str());
    std::string line;
    int lineNumber = 0;
    while (std::getline(cityInput, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripByteOrderMark(line);
        }
        std::string cityName = cleanLine(line);
        if (isSkippedLine(cityName)) {
            continue;
        }
        if (graph->addCity(cityName) < 0) {
            reportError("城市文件", lineNumber, "城市数量超过容量或城市名为空");
            delete graph;
            return nullptr;
        }
    }

    std::ifstream edgeInput(edgesFile.c_str());
    if (!edgeInput.is_open()) {
        std::printf("无法打开路线文件：%s\n", edgesFile.c_str());
        delete graph;
        return nullptr;
    }
    lineNumber = 0;
    while (std::getline(edgeInput, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripByteOrderMark(line);
        }
        std::string edgeText = cleanLine(line);
        if (isSkippedLine(edgeText)) {
            continue;
        }
        std::istringstream parser(edgeText);
        std::string fromText;
        std::string toText;
        std::string modeName;
        std::string fourthToken;
        std::string fifthToken;
        std::string extraToken;
        if (!(parser >> fromText >> toText >> modeName >> fourthToken)) {
            reportError(
                "路线文件",
                lineNumber,
                "格式应为：起点编号 终点编号 方式 费用（或 起点编号 终点编号 方式 权值类型 权值）");
            delete graph;
            return nullptr;
        }
        WeightMetric metric = WeightMetric::COST;
        std::string valueText = fourthToken;
        if (parser >> fifthToken) {
            if (parser >> extraToken) {
                reportError("路线文件", lineNumber, "字段过多");
                delete graph;
                return nullptr;
            }
            if (!parseWeightMetric(fourthToken, metric)) {
                reportError("路线文件", lineNumber, "未知的权值类型 " + fourthToken);
                delete graph;
                return nullptr;
            }
            valueText = fifthToken;
        }
        int from = -1;
        int to = -1;
        if (!parseCityId(fromText, from) || !parseCityId(toText, to)) {
            reportError(
                "路线文件",
                lineNumber,
                "城市编号必须是整数：" + fromText + " 或 " + toText);
            delete graph;
            return nullptr;
        }
        if (!graph->isValidCity(from) || !graph->isValidCity(to)) {
            reportError(
                "路线文件",
                lineNumber,
                "城市编号超出范围：" + fromText + " 或 " + toText);
            delete graph;
            return nullptr;
        }
        TransportMode mode;
        if (!parseTransportMode(modeName, mode)) {
            reportError("路线文件", lineNumber, "未知的交通方式 " + modeName);
            delete graph;
            return nullptr;
        }
        int value = 0;
        if (!parseRouteValue(valueText, value)) {
            reportError(
                "路线文件",
                lineNumber,
                "费用或时间必须是 0 到 " + std::to_string(INF - 1) + " 之间的整数");
            delete graph;
            return nullptr;
        }
        if (graph->getWeight(from, to, mode, metric) != INF) {
            reportError(
                "路线文件",
                lineNumber,
                "路线重复定义 " + fromText + " -> " + toText);
            delete graph;
            return nullptr;
        }
        if (!graph->addRouteWithMetric(from, to, mode, metric, value)) {
            reportError("路线文件", lineNumber, "路线写入失败");
            delete graph;
            return nullptr;
        }
    }
    return graph;
}
