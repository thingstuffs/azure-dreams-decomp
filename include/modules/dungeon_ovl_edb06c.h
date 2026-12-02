#ifndef DUNGEON_OVL_EDB06C_H
#define DUNGEON_OVL_EDB06C_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
struct ObjectNodeHeader;


   /* part_a in spawn_kraken */



   /* elem in spawn_kraken */


extern void *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites a0. */
extern void select_sprite_entry(void *object, s16 table_index, s16 entry_index);
extern void func_80047784(SpriteFrameState *object, s16 table_index, s16 entry_index);
extern void set_animation_child_source(struct SpriteFrameState *, void *, s32);

extern void func_8016AB64(void *actor, void *motion, void *sprite_arg);
extern void func_8016B1A4(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *status);
extern u8 kraken_slot_f_direction_frames[];
extern u8 kraken_slot_f_sleep_direction_frames[];

void * spawn_kraken(s16 spawn_flags, s16 kind_id, s16 variant, s16 spawn_value);
#endif
