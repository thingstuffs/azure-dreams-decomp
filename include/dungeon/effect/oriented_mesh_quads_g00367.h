#ifndef DUNGEON_EFFECT_ORIENTED_MESH_QUADS_G00367_H
#define DUNGEON_EFFECT_ORIENTED_MESH_QUADS_G00367_H
/* Oriented mesh quads shared declarations. */

#include "common.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "shared/sprite_frame_state.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "sdk/libgte.h"


/* Scratchpad work of draw_mesh_quads_with_orientation_mode */
typedef struct OrientedMeshScratch {
    SVECTOR endpoint;
    s32 texture_u;
    s32 texture_v;
    s32 texture_width;
    s32 texture_height;
    u8 pad_018[0x8];
    u32 *ordering_table;
    u16 sprite_flags;
    u8 pad_026[0xA];
    s32 scale_x;
    s32 scale_y;
    s32 scale_z;
    u8 pad_03C[0x34];
    SVECTOR vertices[4];
    s32 depth_cue;
    s32 gte_flag;
    u8 pad_098[0x20];
    ScratchPair start_screen; /* RotTransPers output of the first end */
    u8 pad_0BC[0x4];
    s32 sort_depth;
    u8 pad_0C4[0x20];
    s32 translate_x;
    s32 translate_y;
    s32 translate_z;
    ScratchPair end_screen; /* RotTransPers output of the second end */
    u8 pad_0F4[0xC];
    u16 rotation_x;
    u16 rotation_y;
    u16 rotation_z;
    u8 pad_106[0x2];
    u16 sprite_offset_x;
    u16 sprite_offset_y;
    u8 pad_10C[0x2];
    s16 segment_angle;
} OrientedMeshScratch;

struct ObjectPosition;
s32 draw_linked_oriented_mesh_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *sprite);
void draw_mesh_quads_with_orientation_mode(void *unused, ObjectPosition *endpoints, SpriteFrameState *sprite, s16 depth_bias, s16 orient_mode);

#endif
