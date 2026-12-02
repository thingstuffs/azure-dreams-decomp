#ifndef DUNGEON_OVL_7F535800_H
#define DUNGEON_OVL_7F535800_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
struct ObjectNodeHeader;

extern s32 clown_object_callback_2;
extern s32 D_80159014;
extern s32 clown_slot_c_direction_frames;
extern s32 clown_slot_c_sleep_direction_frames;

extern void *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern void *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern void set_or_clear_actor_status_slot();
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites a0. */

typedef struct S_80158878_1 {
    u8 pad_00[0x13];
    s8 unk_13;
    s32 unk_14;
    u8 pad_18[0x4];
    s32 unk_1C;
} S_80158878_1;   /* var_s0 in spawn_clown_slot_c */

   /* temp_s4 in spawn_clown_slot_c */

typedef struct S_80158878_4 {
    u8 pad_00[0x8C];
    s32 * unk_8C;
    u8 pad_90[0x2];
    s16 unk_92;
    u8 pad_94[0x6];
    u8 unk_9A;
    u8 pad_9B[0x1];
    s8 unk_9C;
} S_80158878_4;   /* temp_s5 in spawn_clown_slot_c */

/* Allocates an object and initializes its state and attached data. */

void *spawn_clown_slot_c(s16 init_flags, s16 pos_x, s16 pos_y, s16 init_value);
#endif
