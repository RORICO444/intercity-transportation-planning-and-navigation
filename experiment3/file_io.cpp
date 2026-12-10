#include "file_io.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace {

const int MAX_EDGE_TOKENS = 5;

LoadResult makeLoadError(int errorLine, const std::string& message) {
    LoadResult result;
    result.ok = false;
    result.errorLine = errorLine;
    result.message = message;
    return result;
}

LoadResult makeLoadSuccess() {
    LoadResult result;
    result.ok = true;
    result.errorLine = 0;
    result.message = "";
    return result;
}

void stripByteOrderMark(std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

void stripTrailingCarriageReturn(std::string& line) {
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
}

bool isBlankCharacter(char character) {
    return character == ' ' || character == '\t';
}

std::string trim(const std::string& text) {
    std::string::size_type begin = 0;
    std::string::size_type end = text.size();
    while (begin < end && isBlankCharacter(text[begin])) {
        ++begin;
    }
    while (end > begin && isBlankCharacter(text[end - 1])) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool containsBlankCharacter(const std::string& text) {
    for (std::string::size_type index = 0; index < text.size(); ++index) {
        if (isBlankCharacter(text[index])) {
            return true;
        }
    }
    return false;
}

std::string toUpperCase(const std::string& text) {
    std::string result = text;
    for (std::string::size_type index = 0; index < result.size(); ++index) {
        result[index] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(result[index])));
    }
    return result;
}

int splitByBlank(const std::string& line, std::string* tokens, int maxTokens) {
    int tokenCount = 0;
    std::string::size_type index = 0;
    while (index < line.size()) {
        while (index < line.size() && isBlankCharacter(line[index])) {
            ++index;
        }
        if (index >= line.size()) {
            break;
        }
        std::string::size_type begin = index;
        while (index < line.size() && !isBlankCharacter(line[index])) {
            ++index;
        }
        if (tokenCount >= maxTokens) {
            return maxTokens + 1;
        }
        tokens[tokenCount] = line.substr(begin, index - begin);
        ++tokenCount;
    }
    return tokenCount;
}

bool parseWeightMetric(const std::string& token, WeightMetric& metric) {
    std::string upperToken = toUpperCase(token);
    if (upperToken == "COST") {
        metric = WeightMetric::COST;
        return true;
    }
    if (upperToken == "TIME") {
        metric = WeightMetric::TIME;
        return true;
    }
    if (upperToken == "DISTANCE") {
        metric = WeightMetric::DISTANCE;
        return true;
    }
    return false;
}

bool parseTransportMode(const std::string& token, TransportMode& mode) {
    std::string upperToken = toUpperCase(token);
    if (upperToken == "ROAD") {
        mode = TransportMode::ROAD;
        return true;
    }
    if (upperToken == "RAILWAY") {
        mode = TransportMode::RAILWAY;
        return true;
    }
    if (upperToken == "AIR") {
        mode = TransportMode::AIR;
        return true;
    }
    return false;
}

bool parseRouteValue(const std::string& token, int& value) {
    if (token.empty()) {
        return false;
    }
    long long parsed = 0;
    for (std::string::size_type index = 0; index < token.size(); ++index) {
        char character = token[index];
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

const char* transportModeName(TransportMode mode) {
    switch (mode) {
        case TransportMode::ROAD:
            return "ROAD";
        case TransportMode::RAILWAY:
            return "RAILWAY";
        case TransportMode::AIR:
            return "AIR";
        case TransportMode::NONE:
            return "NONE";
    }
    return "NONE";
}

const char* weightMetricName(WeightMetric metric) {
    switch (metric) {
        case WeightMetric::COST:
            return "COST";
        case WeightMetric::TIME:
            return "TIME";
        case WeightMetric::DISTANCE:
            return "DISTANCE";
    }
    return "COST";
}

bool loadCityFile(const std::string& citiesFile, Graph& graph, LoadResult& result) {
    std::ifstream cityInput(citiesFile.c_str());
    if (!cityInput.is_open()) {
        result = makeLoadError(0, "无法打开城市文件：" + citiesFile);
        return false;
    }
    std::string line;
    int lineNumber = 0;
    while (std::getline(cityInput, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripByteOrderMark(line);
        }
        stripTrailingCarriageReturn(line);
        std::string cityName = trim(line);
        if (cityName.empty() || cityName[0] == '#') {
            continue;
        }
        if (containsBlankCharacter(cityName)) {
            result = makeLoadError(
                lineNumber,
                "城市文件第 " + std::to_string(lineNumber) +
                    " 行：城市名不能包含空白字符");
            return false;
        }
        if (graph.getCityId(cityName) >= 0) {
            result = makeLoadError(
                lineNumber,
                "城市文件第 " + std::to_string(lineNumber) +
                    " 行：城市重复定义 " + cityName);
            return false;
        }
        graph.addCity(cityName);
    }
    if (graph.getCityCount() == 0) {
        result = makeLoadError(0, "城市文件中没有任何城市：" + citiesFile);
        return false;
    }
    return true;
}

bool loadEdgeFile(const std::string& edgesFile, Graph& graph, LoadResult& result) {
    std::ifstream edgeInput(edgesFile.c_str());
    if (!edgeInput.is_open()) {
        result = makeLoadError(0, "无法打开路线文件：" + edgesFile);
        return false;
    }
    std::string line;
    std::string tokens[MAX_EDGE_TOKENS];
    int lineNumber = 0;
    while (std::getline(edgeInput, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripByteOrderMark(line);
        }
        stripTrailingCarriageReturn(line);
        std::string trimmedLine = trim(line);
        if (trimmedLine.empty() || trimmedLine[0] == '#') {
            continue;
        }
        int tokenCount = splitByBlank(trimmedLine, tokens, MAX_EDGE_TOKENS);
        if (tokenCount != 4 && tokenCount != 5) {
            result = makeLoadError(
                lineNumber,
                "路线文件第 " + std::to_string(lineNumber) +
                    " 行：字段数量应为 4 或 5，实际为 " +
                    std::to_string(tokenCount));
            return false;
        }
        int from = graph.getCityId(tokens[0]);
        if (from < 0) {
            result = makeLoadError(
                lineNumber,
                "路线文件第 " + std::to_string(lineNumber) +
                    " 行：未定义的城市 " + tokens[0]);
            return false;
        }
        int to = graph.getCityId(tokens[1]);
        if (to < 0) {
            result = makeLoadError(
                lineNumber,
                "路线文件第 " + std::to_string(lineNumber) +
                    " 行：未定义的城市 " + tokens[1]);
            return false;
        }
        TransportMode mode;
        if (!parseTransportMode(tokens[2], mode)) {
            result = makeLoadError(
                lineNumber,
                "路线文件第 " + std::to_string(lineNumber) +
                    " 行：未知的交通方式 " + tokens[2]);
            return false;
        }
        WeightMetric metric = WeightMetric::COST;
        int valueIndex = 3;
        if (tokenCount == 5) {
            if (!parseWeightMetric(tokens[3], metric)) {
                result = makeLoadError(
                    lineNumber,
                    "路线文件第 " + std::to_string(lineNumber) +
                        " 行：未知的权值类型 " + tokens[3]);
                return false;
            }
            valueIndex = 4;
        }
        int value = 0;
        if (!parseRouteValue(tokens[valueIndex], value)) {
            result = makeLoadError(
                lineNumber,
                "路线文件第 " + std::to_string(lineNumber) +
                    " 行：费用必须是 0 到 " + std::to_string(INF - 1) +
                    " 之间的整数，实际为 " + tokens[valueIndex]);
            return false;
        }
        if (graph.getWeight(from, to, mode, metric) != INF) {
            result = makeLoadError(
                lineNumber,
                "路线文件第 " + std::to_string(lineNumber) +
                    " 行：路线重复定义 " + tokens[0] + " -> " + tokens[1]);
            return false;
        }
        graph.addRouteByMetric(from, to, mode, metric, value);
    }
    return true;
}

}

LoadResult initGraphFromFile(
    const std::string& citiesFile,
    const std::string& edgesFile,
    Graph& graph
) {
    LoadResult result = makeLoadSuccess();
    if (!loadCityFile(citiesFile, graph, result)) {
        return result;
    }
    if (!loadEdgeFile(edgesFile, graph, result)) {
        return result;
    }
    return makeLoadSuccess();
}

bool saveGraphToFile(
    const std::string& citiesFile,
    const std::string& edgesFile,
    const Graph& graph
) {
    std::ofstream cityOutput(citiesFile.c_str());
    if (!cityOutput.is_open()) {
        return false;
    }
    cityOutput << "# 城市列表：每行一个城市名\n";
    for (int cityId = 0; cityId < graph.getCityCount(); ++cityId) {
        cityOutput << graph.getCityName(cityId) << "\n";
    }
    cityOutput.close();
    if (!cityOutput) {
        return false;
    }

    std::ofstream edgeOutput(edgesFile.c_str());
    if (!edgeOutput.is_open()) {
        return false;
    }
    edgeOutput << "# 路线列表：起点 终点 方式 权值类型 权值\n";
    const TransportMode modes[MODE_COUNT] = {
        TransportMode::ROAD,
        TransportMode::RAILWAY,
        TransportMode::AIR
    };
    const WeightMetric metrics[METRIC_COUNT] = {
        WeightMetric::COST,
        WeightMetric::TIME,
        WeightMetric::DISTANCE
    };
    for (int from = 0; from < graph.getCityCount(); ++from) {
        for (int to = 0; to < graph.getCityCount(); ++to) {
            for (int modeIndex = 0; modeIndex < MODE_COUNT; ++modeIndex) {
                for (int metricIndex = 0; metricIndex < METRIC_COUNT; ++metricIndex) {
                    int value = graph.getWeight(
                        from,
                        to,
                        modes[modeIndex],
                        metrics[metricIndex]);
                    if (value == INF) {
                        continue;
                    }
                    edgeOutput << graph.getCityName(from) << " "
                               << graph.getCityName(to) << " "
                               << transportModeName(modes[modeIndex]) << " "
                               << weightMetricName(metrics[metricIndex]) << " "
                               << value << "\n";
                }
            }
        }
    }
    edgeOutput.close();
    return static_cast<bool>(edgeOutput);
}
