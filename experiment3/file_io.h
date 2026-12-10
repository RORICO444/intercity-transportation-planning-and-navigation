#ifndef EXPERIMENT3_FILE_IO_H
#define EXPERIMENT3_FILE_IO_H

#include "graph.h"

#include <string>

struct LoadResult {
    bool ok;
    int errorLine;
    std::string message;
};

LoadResult initGraphFromFile(
    const std::string& citiesFile,
    const std::string& edgesFile,
    Graph& graph
);

bool saveGraphToFile(
    const std::string& citiesFile,
    const std::string& edgesFile,
    const Graph& graph
);

#endif
