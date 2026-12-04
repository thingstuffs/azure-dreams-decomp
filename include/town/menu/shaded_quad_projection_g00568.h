#ifndef TOWN_MENU_SHADED_QUAD_PROJECTION_G00568_H
#define TOWN_MENU_SHADED_QUAD_PROJECTION_G00568_H

struct ObjectPosition;
/* inferred-strong shaded_quad_projection_g00568; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A56D0. */

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"

#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
typedef POLY_G4 ShadedQuadPacket;

typedef struct InputPair {
    u32 first;
    u32 second;
} InputPair;

typedef struct OutputPair {
    u16 first;
    u16 second;
    u32 pad;
} OutputPair;




/* Functions defined in this translation unit. */
void project_and_enqueue_shaded_quad(SVECTOR vertex_0, SVECTOR vertex_1, SVECTOR vertex_2, SVECTOR vertex_3, s32 shade);
void draw_segmented_menu_ring(struct ObjectPosition *center_source, s32 radius_a, s32 radius_b, s16 segment_arg);

#endif
