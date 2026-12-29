#ifndef ENGINE_GRAPHICS_FRAME_CONTEXT_H
#define ENGINE_GRAPHICS_FRAME_CONTEXT_H
#include "shared/gpu_packets.h"

typedef struct OrderingTable {
    u32 ot[GPU_ORDER_COUNT];
} OrderingTable;

extern OrderingTable alternate_frame_ordering_table;
#endif
