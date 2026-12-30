#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/direction.h"

/* Returns the eight-way direction from Beldo's tile to the player's tile. */
s32 get_script_actor_heading_to_player(void) {
    u16 facing_flags;
    SpriteFrameState *sprite;

    sprite = beldo_actor_node->sprite;
    return ((s16)get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                      reference_tile_object.tile_y, &facing_flags) >>
            DIRECTION_SHIFT);
}
