#ifndef EXPERIMENT3_TYPES_H
#define EXPERIMENT3_TYPES_H

#include <string>

const int INF = 0x3f3f3f3f;
const int METRIC_COUNT = 2;

enum class TransportMode {
    ROAD,
    RAILWAY,
    AIR,
    NONE
};

enum class WeightMetric {
    COST,
    TIME
};

struct PreInfo {
    int preVex;
    TransportMode transportMode;
};

struct EdgeWeight {
    int value[METRIC_COUNT];
};

#endif
