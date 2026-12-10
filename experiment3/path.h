#ifndef EXPERIMENT3_PATH_H
#define EXPERIMENT3_PATH_H

#include "graph.h"

#include <string>

bool buildRouteText(
    const Graph& graph,
    int start,
    int end,
    const PreInfo preInfo[],
    std::string& routeText
);

#endif
