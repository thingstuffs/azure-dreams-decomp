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
#include "dungeon/system/random.h"

typedef unsigned long uptr;



#include "engine/graphics/select_sprite_entry_api.h"
struct SpriteFrameState;
#include "engine/texture.h"

#include "dungeon/data.h"
void child_object_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 univern_slot_f_direction_frames[];
extern u8 univern_slot_f_sleep_direction_frames[];

/* Allocates and initializes an object and its child display items. */

struct ActorRecord *allocate_object_and_child_display_items(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
