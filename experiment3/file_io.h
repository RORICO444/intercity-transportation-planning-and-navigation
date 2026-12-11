#ifndef EXPERIMENT3_FILE_IO_H
#define EXPERIMENT3_FILE_IO_H

#include "graph.h"

#include <string>

Graph* loadGraph(const std::string& citiesFile, const std::string& edgesFile);

#endif
