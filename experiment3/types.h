#ifndef EXPERIMENT3_TYPES_H
#define EXPERIMENT3_TYPES_H

#include <string>

const int INF = 0x3f3f3f3f;
const int MODE_COUNT = 3;
const int METRIC_COUNT = 3;

enum class TransportMode {
    ROAD,
    RAILWAY,
    AIR,
    NONE
};

enum class WeightMetric {
    COST,
    TIME,
    DISTANCE
};

struct PreInfo {
    int preVex;
    TransportMode transportMode;
};

#endif
