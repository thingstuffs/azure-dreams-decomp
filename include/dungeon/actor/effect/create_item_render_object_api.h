#ifndef DUNGEON_ACTOR_EFFECT_CREATE_ITEM_RENDER_OBJECT_API_H
#define DUNGEON_ACTOR_EFFECT_CREATE_ITEM_RENDER_OBJECT_API_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_item_entries.h"

/* Own header so callers that keep a local find_floor_item_at_world_position view (viper) can reach it without dungeon/actor/effect.h. */
/* item is the four-byte item record, which get_item_sprite_source reads through void *; the tile-centered and timed
 * item effects pass the held s32 * word view of it (place_item_at_valid_floor_position arg 5,
 * held until its monster byte-array callers are typed). */
ObjectNodeHeader *create_item_render_object(void *parent, void *item, s16 x, s32 y, s16 z);

#endif
