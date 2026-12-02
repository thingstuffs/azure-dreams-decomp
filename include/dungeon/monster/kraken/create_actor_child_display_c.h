#ifndef DUNGEON_OVL_EE706C_H
#define DUNGEON_OVL_EE706C_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
struct ObjectNodeHeader;


   /* part_a in func_8015E86C */



   /* elem in func_8015E86C */


extern s32 generate_random_value(void);
extern void select_sprite_entry(void *object, s16 table_index, s16 entry_index);
extern void func_80047784(SpriteFrameState *object, s16 table_index, s16 entry_index);
extern void set_animation_child_source(struct SpriteFrameState *, void *, s32);

extern void func_8015EB64(void *actor, void *motion, void *sprite_arg);
extern void func_8015F1A4(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *status);
extern u8 kraken_slot_d_direction_frames[];
extern u8 kraken_slot_d_sleep_direction_frames[];

void * spawn_kraken(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);
#endif
