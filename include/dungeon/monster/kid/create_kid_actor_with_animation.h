#ifndef DUNGEON_OVL_A130DC_H
#define DUNGEON_OVL_A130DC_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "shared/entity.h"

typedef unsigned long uptr;



extern s32 generate_random_value(void);
#include "engine/graphics/select_sprite_entry_api.h"
struct SpriteFrameState;
#include "engine/texture.h"

#include "dungeon/data.h"
void child_object_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_80170BF8(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/monster/kid_frames.h"
#include "dungeon/effect/sprite.h"

#endif
