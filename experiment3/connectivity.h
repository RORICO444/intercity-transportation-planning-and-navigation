#ifndef EXPERIMENT3_CONNECTIVITY_H
#define EXPERIMENT3_CONNECTIVITY_H

#include "dijkstra.h"

// Checks directed reachability using the selected modes. Invalid IDs or masks return false.
bool isConnected(const Graph& graph, int startId, int endId, int modeMask);

#endif
