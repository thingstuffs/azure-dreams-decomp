#ifndef DUNGEON_LEVEL_DRAW_BACKGROUND_CYLINDER_H
#define DUNGEON_LEVEL_DRAW_BACKGROUND_CYLINDER_H
struct ObjectPosition;
/* Depth strip projection shared declarations. */

#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgte.h"

#include "dungeon/actor/phase_body.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"

enum {
    DEPTH_STRIP_COUNT = 14,
    DEPTH_STRIP_HEIGHT = 3584,
    DEPTH_STRIP_SHADE_STEP = 0x10,
    DEPTH_STRIP_START_SHADE = 0xE0
};

/* For each segment of the background cylinder, the drawer puts four X and Y pairs in this scratchpad block. The
 * strip projector supplies Z. */
typedef struct DepthStripScratch {
    u8 pad_00[8];
    s32 texture_u;
    s32 texture_v;
    s32 width_then_right_u;
    s32 height_then_packed_bottom_v;
    u8 pad_18[8];
    u32 *order_tags;
    u8 pad_24[0x4C];
    SVECTOR vertices[4];
    s32 depth_step;
    s32 projection_94;
    u8 pad_98[0x28];
    s32 projection_C0;
    u8 pad_C4[0x2C];
    PackedScreenPoint screen[4];
    u8 pad_100[0x18];
    SpritePartCommand *parts;
} DepthStripScratch;

extern void AddPrim();
void SetPolyGT4(void *);

s32 draw_background_cylinder(ObjectPhaseBody *shape, struct ObjectPosition *unused_position, SpriteFrameState *sprite);
/* packet_buffer holds the two quads of each visible strip; returns the next free packet, or null when none was drawn. */
ShadedTexturedQuad *project_depth_strips_and_quads(ObjectPhaseBody *origin, SpriteFrameState *unused_sprite,
                                                   DepthStripScratch *scratch, ShadedTexturedQuad *packet_buffer,
                                                   s16 texture_bank);

#endif
