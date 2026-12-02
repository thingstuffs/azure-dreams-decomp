#ifndef DUNGEON_OVL_F95070_H
#define DUNGEON_OVL_F95070_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
struct R03_80170A28_S_80170A28_2;
struct ObjectNodeHeader;

typedef s32 M2C_UNK;




extern s32 generate_random_value(void);
extern void func_80158A3C(void *entity, struct R03_80170A28_S_80170A28_2 *motion, void *part);
extern void dispatch_ability_action(ActorRecord *actor_in, ObjectPosition *actor_data_in, SpriteFrameState *sprite_in, ActorRecord *status_in);
extern u8 naplass_slot_c_direction_frames[];
extern u8 naplass_slot_c_sleep_direction_frames[];

void * spawn_naplass(s16 kind_flags, s16 part_value_24, s16 part_value_25, s16 part_value_0a);
#endif
