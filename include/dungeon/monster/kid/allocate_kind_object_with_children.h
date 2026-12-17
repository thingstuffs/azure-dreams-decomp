#ifndef DUNGEON_OVL_A2B0DC_H
#define DUNGEON_OVL_A2B0DC_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"

typedef unsigned long uptr;

   /* object in func_801588DC */


   /* item in func_801588DC */


extern s32 generate_random_value(void);
#include "engine/graphics/select_sprite_entry_api.h"
struct SpriteFrameState;
#include "engine/texture.h"

extern u8 child_texture_entries[];
extern u8 child_object_update_address[];
void D_80158BF8(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80159400(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kid_slot_c_direction_frames[];
extern u8 kid_slot_c_child_display_direction_frames[];
extern u8 kid_slot_c_sleep_direction_frames[];

/* Allocate and initialize an object and its child items for the given kind. */

void *spawn_kid(s32 kind, s32 part_x, s32 part_y, s32 copy_value);
#endif
