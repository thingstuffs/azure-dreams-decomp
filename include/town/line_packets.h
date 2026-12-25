#ifndef TOWN_LINE_PACKETS_H
#define TOWN_LINE_PACKETS_H

#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"

/* Shaded two-point line, five words. Each point is stored as one packed screen coordinate,
 * and the packet is linked by its low 24 address bits. */
typedef struct GradientLinePacket {
    GpuLinkTag tag;
    SpriteColor color0;
    int xy0;
    SpriteColor color1;
    int xy1;
} GradientLinePacket;

#endif
