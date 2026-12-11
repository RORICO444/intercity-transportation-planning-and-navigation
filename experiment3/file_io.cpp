#include "file_io.h"

#include <cstdio>
#include <fstream>
#include <sstream>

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

int countCities(const std::string& citiesFile) {
    std::ifstream input(citiesFile.c_str());
    if (!input.is_open()) {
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

void reportError(const std::string& fileName, int lineNumber, const std::string& reason) {
    std::printf("%s第 %d 行：%s\n", fileName.c_str(), lineNumber, reason.c_str());
}

}

Graph* loadGraph(const std::string& citiesFile, const std::string& edgesFile) {
    int cityCount = countCities(citiesFile);
    if (cityCount == 0) {
        std::printf("无法读取城市文件：%s\n", citiesFile.c_str());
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
        if (graph->findCity(cityName) >= 0) {
            reportError("城市文件", lineNumber, "城市重复定义 " + cityName);
            delete graph;
            return nullptr;
        }
        graph->addCity(cityName);
    }

    std::ifstream edgeInput(edgesFile.c_str());
    if (!edgeInput.is_open()) {
        std::printf("无法读取路线文件：%s\n", edgesFile.c_str());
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
        std::string fromName;
        std::string toName;
        std::string modeName;
        int cost = 0;
        if (!(parser >> fromName >> toName >> modeName >> cost)) {
            reportError("路线文件", lineNumber, "格式应为：起点 终点 方式 费用");
            delete graph;
            return nullptr;
        }
        int from = graph->findCity(fromName);
        int to = graph->findCity(toName);
        if (from < 0 || to < 0) {
            reportError("路线文件", lineNumber, "未定义的城市 " + fromName + " 或 " + toName);
            delete graph;
            return nullptr;
        }
        TransportMode mode;
        if (!parseTransportMode(modeName, mode)) {
            reportError("路线文件", lineNumber, "未知的交通方式 " + modeName);
            delete graph;
            return nullptr;
        }
        if (cost < 0 || cost >= INF) {
            reportError("路线文件", lineNumber, "费用超出范围");
            delete graph;
            return nullptr;
        }
        graph->addRoute(from, to, mode, cost);
    }
    return graph;
}
