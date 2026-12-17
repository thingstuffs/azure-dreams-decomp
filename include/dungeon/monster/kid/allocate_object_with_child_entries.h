#ifndef DUNGEON_OVL_A250DC_H
#define DUNGEON_OVL_A250DC_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"

typedef unsigned long uptr;

   /* object in func_8015E8DC */




   /* item in func_8015E8DC */


extern s32 generate_random_value(void);
#include "engine/graphics/select_sprite_entry_api.h"
struct SpriteFrameState;
#include "engine/texture.h"

extern u8 child_texture_entries[];
extern u8 child_object_update_address[];
void D_8015EBF8(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);
void D_8015F400(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 kid_slot_d_direction_frames[];
extern u8 kid_slot_d_sleep_direction_frames[];

/* Allocate and initialize an object and its child entries. */

void *spawn_kid(s32 kind, s32 part_byte_24, s32 part_byte_25, s32 copy_value);
#endif
