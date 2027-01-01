#ifndef TOWN_SCENE_MONSTER_HUT_FADING_HATCH_RING_H
#define TOWN_SCENE_MONSTER_HUT_FADING_HATCH_RING_H

struct ObjectPosition;

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"

#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "engine/graphics/sprite_scratch.h"
typedef POLY_G4 ShadedQuadPacket;

typedef struct OutputPair {
    SpriteLinkedCorner projected;
    u32 pad;
} OutputPair;

void project_and_enqueue_shaded_quad(SVECTOR vertex_0, SVECTOR vertex_1, SVECTOR vertex_2, SVECTOR vertex_3, s32 shade);

#endif
