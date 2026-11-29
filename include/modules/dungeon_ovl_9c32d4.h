#ifndef DUNGEON_OVL_9C32D4_H
#define DUNGEON_OVL_9C32D4_H

#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/slus_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/level.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
typedef struct ovl_9c32d4_809A32D4_S_80174AD4_2 {
    u8 pad_00[0x3];
    s8 unk_03;
    s32 unk_04;
    u16 unk_08;
    s16 unk_0A;
    s32 unk_0C;
} ovl_9c32d4_809A32D4_S_80174AD4_2;
typedef struct ovl_9c32d4_809A32D4_S_80174AD4_4 {
    u8 pad_00[0xC];
    u8 unk_0C;
} ovl_9c32d4_809A32D4_S_80174AD4_4;
typedef struct {
    u16 x;
    s16 y;
    s16 w;
    s16 h;
    s16 u;
    s16 v;
} ovl_9c32d4_809A32D4_LocalArgs;
#define DUNGEON_INITIAL (g_game_work.draw_buffer)
#define DUNGEON_FROM_PAGE (g_game_work.draw_buffer)
typedef struct ovl_9c32d4_809A35A0_S_80174DA0_3 {
    u8 pad_00[0x6];
    s16 unk_06;
    void * unk_08;
    s32 unk_0C;
    u8 pad_10[0xC];
    s16 unk_1C;
    s16 unk_1E;
} ovl_9c32d4_809A35A0_S_80174DA0_3;
typedef struct ovl_9c32d4_809A38E4_S_801750E4_0_pre {
    s16 unk_00;
    s16 unk_02;
    u8 unk_04;
    u8 unk_05;
    u8 pad_06[0x6];
    s16 unk_0C;
    s16 unk_0E;
    u8 unk_10;
    u8 unk_11;
} ovl_9c32d4_809A38E4_S_801750E4_0_pre;
typedef struct ovl_9c32d4_809A38E4_S_801750E4_0 {
    u16 unk_00;
    u8 pad_02[0x4];
    s16 unk_06;
    s16 unk_08;
    u8 unk_0A;
    u8 unk_0B;
    u8 pad_0C[0x6];
    s16 unk_12;
    s16 unk_14;
    u8 unk_16;
    u8 unk_17;
} ovl_9c32d4_809A38E4_S_801750E4_0;
typedef struct ovl_9c32d4_809A38E4_Elem {
    u32 color;
    s16 x;
    s16 y;
    u8  a;
    u8  b;
    u16 code;
} ovl_9c32d4_809A38E4_Elem;
typedef struct ovl_9c32d4_809A38E4_Block {
    u32 tag;
    ovl_9c32d4_809A38E4_Elem e[4];
} ovl_9c32d4_809A38E4_Block;
typedef struct ovl_9c32d4_809A38E4_RingRadii {
    u16 inner_x;
    u16 inner_y;
    u16 outer_x;
    u16 outer_y;
} ovl_9c32d4_809A38E4_RingRadii;
extern void register_node(void *, void *);
void emit_concentric_ellipse_quads(u16 radius_a_x, u16 radius_a_y, u16 radius_b_x, u16 radius_b_y,
                   u16 center_x, s16 center_y, s32 *color_b_ptr, s32 *color_a_ptr,
                   u32 *draw_bucket, s32 start_segment, s32 end_segment);
extern void *allocate_list_node();
extern void *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern u8 D_80175F90[12];
extern u8 D_80175F9C[12];
static __inline__ s16 project_ring_coordinate(s32 radius, s32 trig, u16 center);
#endif
