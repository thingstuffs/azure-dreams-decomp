#ifndef DUNGEON_ACTOR_EFFECT_CREATE_ITEM_RENDER_OBJECT_API_H
#define DUNGEON_ACTOR_EFFECT_CREATE_ITEM_RENDER_OBJECT_API_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_item_entries.h"

/* Own header so callers that keep a local find_floor_item_at_tile_and_height view (viper) can reach it without dungeon/actor/effect.h. */
/* item is the four-byte item record: every caller passes one (the player's pending or held item, a floor item,
 * the placement formal of the tile-centered and timed item effects); get_item_sprite_source reads its kind
 * and subtype. */
ObjectNodeHeader *create_item_render_object(ObjectNodeHeader **list_head, DungeonItemEntry *item, s16 x, s32 y, s16 z);

#endif
