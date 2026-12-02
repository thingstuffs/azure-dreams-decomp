#ifndef DUNGEON_OVL_FA1070_H
#define DUNGEON_OVL_FA1070_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
struct R03_80170A28_S_80170A28_2;

typedef s32 M2C_UNK;


   /* part_a in func_8014C870 */


typedef struct Work {
    u8 pad14[0x14];
    s32 flags14;
    u8 pad18[4];
    s32 flags1c;
} Work;

extern s32 generate_random_value(void);
extern void set_or_clear_actor_status_slot(void *, s32, s32);
extern void func_8014CA3C(void *entity, struct R03_80170A28_S_80170A28_2 *motion, void *part);
extern void dispatch_dungeon_actor_behavior_and_facing(ActorRecord *actor_in, ObjectPosition *actor_data_in, SpriteFrameState *sprite_in, ActorRecord *status_in);
extern u8 naplass_slot_a_direction_frames[];
extern u8 naplass_slot_a_sleep_direction_frames[];

void * spawn_naplass(s16 kind_flags, s16 grid_x, s16 grid_y, s16 part_value);
#endif
