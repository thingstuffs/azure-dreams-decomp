#ifndef DUNGEON_OVL_C3B09C_H
#define DUNGEON_OVL_C3B09C_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"

typedef unsigned long uptr;

   /* object in func_8016A89C */


   /* item in func_8016A89C */


extern s32 generate_random_value(void);
extern void select_sprite_entry(void *, s32, s32);
extern void func_80047784(void *, s32, s32);
struct SpriteFrameState;
extern void set_animation_child_source(struct SpriteFrameState *, void *, s32);

extern u8 child_texture_entries[];
extern u8 child_object_update_address[];
extern u8 D_8016ABB8[];
extern u8 D_8016B3A8[];
extern u8 univern_slot_f_direction_frames[];
extern u8 univern_slot_f_sleep_direction_frames[];

/* Allocates and initializes an object and its child display items. */

void *allocate_object_and_child_display_items(s32 kind, s32 part_x, s32 part_y, s32 copy_value);
#endif
