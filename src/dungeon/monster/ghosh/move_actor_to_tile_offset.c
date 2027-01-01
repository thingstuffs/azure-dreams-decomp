#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/tile_object.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"

/* Reveal Ghosh, move it to the selected offset from the player's tile and update both tiles' occupancy. */
void move_actor_to_tile_offset(s32 offset_index) {
    GhoshActorTileOffsets offsets = {{
        { 1, 244 }, { 8, 248 }, { 8, 249 }, { 6, 7 }, { 248, 248 }, { 1, 242 }
    }};
    s32 old_tile_mask;
    struct GhoshActorTileStep *xy_offset;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    SpriteFrameState *origin;
    ObjectNodeHeader *node;
    ActorRecord *actor;
    s32 state_flags;
    s32 x;
    s32 y;
    s32 updated_y;

    node = ghosh_actor_node;
    sprite = node->sprite;
    old_tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    actor = NODE_BODY(node);
    position = node->position;
    sprite->flags &= ~SPRITE_HIDDEN;
    x = sprite->tile_x;
    y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        old_tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, old_tile_mask);
    origin = &reference_tile_object;
    xy_offset = &offsets.tile[offset_index];
    sprite->tile_x = origin->tile_x + xy_offset->dx;
    sprite->tile_y = origin->tile_y + xy_offset->dy;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    state_flags = actor->creature.state_flags;
    x = sprite->tile_x;
    updated_y = sprite->tile_y;
    if (state_flags & ACTOR_PLAYER_SIDE) {
        set_tile_flags_or_count_occupant(x, updated_y, TILE_PLAYER_SIDE_COUNT_MASK);
    } else {
        set_tile_flags_or_count_occupant(x, updated_y, TILE_OTHER_SIDE_COUNT_MASK);
    }
}
