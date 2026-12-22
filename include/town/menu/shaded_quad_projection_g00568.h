#ifndef TOWN_MENU_SHADED_QUAD_PROJECTION_G00568_H
#define TOWN_MENU_SHADED_QUAD_PROJECTION_G00568_H

struct ObjectPosition;

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"

#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
typedef POLY_G4 ShadedQuadPacket;

typedef struct OutputPair {
    u16 first;
    u16 second;
    u32 pad;
} OutputPair;




/* Functions defined in this file. */
void project_and_enqueue_shaded_quad(SVECTOR vertex_0, SVECTOR vertex_1, SVECTOR vertex_2, SVECTOR vertex_3, s32 shade);

#endif
