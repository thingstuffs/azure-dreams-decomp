#ifndef DUNGEON_EFFECT_ENTITY_SPRITE_INITIALIZATION_G00339_H
#define DUNGEON_EFFECT_ENTITY_SPRITE_INITIALIZATION_G00339_H
#include "dungeon/level.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"


struct ObjectNodeHeader;
struct SpriteFrameState;
/* Entity sprite initialization shared declarations. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/effect/tracked_sprite.h"



void place_manoeva_actor(ObjectNodeHeader *node, ObjectPosition *position,struct SpriteFrameState *sprite, s16 unused);

#endif
