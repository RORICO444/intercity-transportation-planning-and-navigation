#ifndef EXPERIMENT3_TYPES_H
#define EXPERIMENT3_TYPES_H

#include <string>

const int INF = 0x3f3f3f3f;

enum class TransportMode {
    ROAD,
    RAILWAY,
    AIR,
    NONE
};

struct PreInfo {
    int preVex;
    TransportMode transportMode;
};

#endif
