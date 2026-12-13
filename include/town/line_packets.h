#ifndef TOWN_LINE_PACKETS_H
#define TOWN_LINE_PACKETS_H

#include "shared/gpu_packets.h"

/* The two-vertex line renderer reserves five words, copies both colors and
 * projected XY pairs, and links the packet by its low 24 address bits. */
typedef struct TownGradientLinePacket {
    GpuLinkTag tag;
    int first_color;
    int first_xy;
    int second_color;
    int second_xy;
} TownGradientLinePacket;

#endif
