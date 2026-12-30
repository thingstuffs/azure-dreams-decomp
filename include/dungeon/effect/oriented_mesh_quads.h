#ifndef DUNGEON_EFFECT_ORIENTED_MESH_QUADS_H
#define DUNGEON_EFFECT_ORIENTED_MESH_QUADS_H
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
#include "shared/vector.h"

/* These offsets share the matrix and vertex slots of SpriteQuadScratch. */
typedef struct OrientedMeshScratch {
    /* 0x000 */ SVECTOR endpoint; /* integer XYZ input for each call to RotTransPers */
    /* 0x008 */ s32 uv_u_start;
    /* 0x00C */ s32 uv_v_start; /* first V, shifted into the high byte for the packet */
    /* 0x010 */ s32 uv_u_extent; /* width, then inclusive final U */
    /* 0x014 */ s32 uv_v_extent; /* height, then inclusive final V in the high byte */
    /* 0x018 */ u8 pad_018[0x8];
    /* 0x020 */ u32 *ordering_table;
    /* 0x024 */ u16 sprite_flags;
    /* 0x026 */ u8 pad_026[0xA];
    /* 0x030 */ VECTOR input; /* camera angles, then sprite scale */
    /* 0x040 */ VECTOR translation; /* SpriteQuadScratch.translation in the shared layout */
    /* 0x050 */ MATRIX composed_matrix;
    /* 0x070 */ SVECTOR vertices[4];
    /* 0x090 */ s32 depth_cue;
    /* 0x094 */ s32 gte_flag;
    /* 0x098 */ u8 pad_098[0x20];
    /* 0x0B8 */ PackedScreenPoint start; /* first projected endpoint */
    /* 0x0BC */ u8 pad_0BC[0x4];
    /* 0x0C0 */ s32 sort_depth; /* first depth, then mean, then biased ordering bucket */
    /* 0x0C4 */ u8 pad_0C4[0xC];
    /* 0x0D0 */ MATRIX local_matrix;
    /* 0x0F0 */ PackedScreenPoint end; /* second projected endpoint */
    /* 0x0F4 */ u8 pad_0F4[0xC];
    /* 0x100 */ SVECTOR angles;
    /* 0x108 */ u16 sprite_offset_x;
    /* 0x10A */ u16 sprite_offset_y;
    /* 0x10C */ u8 pad_10C[0x2];
    /* 0x10E */ s16 segment_angle;
} OrientedMeshScratch;

struct ObjectPosition;
s32 draw_linked_oriented_mesh_quads(void *first_body, struct ObjectPosition *position, SpriteFrameState *sprite);
void draw_mesh_quads_with_orientation_mode(void *unused, ObjectPosition *endpoints, SpriteFrameState *sprite,
                                           s16 depth_bias, s16 orient_mode);

#endif
