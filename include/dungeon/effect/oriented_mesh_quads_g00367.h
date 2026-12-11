#ifndef DUNGEON_EFFECT_ORIENTED_MESH_QUADS_G00367_H
#define DUNGEON_EFFECT_ORIENTED_MESH_QUADS_G00367_H
/* Oriented mesh quads shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:dungeon/func_800C9858. */

#include "common.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "shared/sprite_frame_state.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"


/* arg2_hold in draw_mesh_quads_with_orientation_mode */

/* arg1 in draw_mesh_quads_with_orientation_mode */

/* (s32 *)end_depth in draw_mesh_quads_with_orientation_mode */
typedef struct OrientedMeshScratch {
    u16 endpoint_x;
    u16 endpoint_y;
    u16 endpoint_z;
    u8 pad_006[0x2];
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
    u16 unk_070;
    u16 unk_072;
    u16 unk_074;
    u8 pad_076[0x2];
    u16 unk_078;
    u16 unk_07A;
    u16 unk_07C;
    u8 pad_07E[0x2];
    u16 unk_080;
    u16 unk_082;
    u16 unk_084;
    u8 pad_086[0x2];
    u16 unk_088;
    u16 unk_08A;
    u16 unk_08C;
    u8 pad_08E[0x2];
    s32 depth_cue;
    s32 gte_flag;
    u8 pad_098[0x20];
    u16 start_screen_x;
    u16 start_screen_y;
    u8 pad_0BC[0x4];
    s32 sort_depth;
    u8 pad_0C4[0x20];
    s32 translate_x;
    s32 translate_y;
    s32 translate_z;
    u16 end_screen_x;
    u16 end_screen_y;
    u8 pad_0F4[0xC];
    u16 rotation_x;
    u16 rotation_y;
    u16 rotation_z;
    u8 pad_106[0x2];
    u16 sprite_offset_x;
    u16 sprite_offset_y;
    u8 pad_10C[0x2];
    u16 segment_angle;
} OrientedMeshScratch;

typedef struct S_800CEFB8_6 {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
    u8 unk_03;
    u16 unk_04;
    u16 unk_06;
    u8 unk_08;
    u8 unk_09;
    u8 unk_0A;
    u8 unk_0B;
} S_800CEFB8_6;

struct MATRIX *CompMatrix(void *, void *, void *);
s32 PushMatrix(void);
struct MATRIX *ScaleMatrix(void *, void *);
void SetRotMatrix(void *);
void SetTransMatrix(void *);
s32 RotTransPers(void *, s32 *, s32 *, s32 *);
s32 RotTransPers4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
s32 RotMatrix(void *, void *);
u16 ratan2();

/* Functions defined in this translation unit. */
struct ObjectPosition;
s32 draw_linked_oriented_mesh_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *data);
void draw_mesh_quads_with_orientation_mode(void *unused, ObjectPosition *endpoints, SpriteFrameState *sprite, s16 depth_bias, s16 orient_mode);

#endif
