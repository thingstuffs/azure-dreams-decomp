#ifndef DUNGEON_OVL_C4709C_H
#define DUNGEON_OVL_C4709C_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"

typedef unsigned long uptr;





extern s32 generate_random_value(void);
#include "engine/graphics/select_sprite_entry_api.h"
struct SpriteFrameState;
#include "engine/texture.h"

#include "dungeon/data.h"
void child_object_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Allocates and initializes an object and its child display items. */

#endif
