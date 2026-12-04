#ifndef DUNGEON_OVL_C5909C_H
#define DUNGEON_OVL_C5909C_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"

typedef unsigned long uptr;

   /* object in func_8014C89C */


   /* item in func_8014C89C */



extern s32 generate_random_value(void);
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/texture.h"

extern void func_8014CBB8(void *actor, void *motion, SpriteFrameState *object);
extern u8 univern_slot_a_direction_frames[];
extern u8 univern_slot_a_sleep_direction_frames[];

void * spawn_univern_actor(s32 kind, s32 part_byte_24, s32 part_byte_25, s32 copy_halfword);
#endif
