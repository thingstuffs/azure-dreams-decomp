#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/tile_overlap_recovery.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
/* Resets entity state, selects a new position, and increments the dungeon counter. */
void begin_actor_random_warp(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity_state) {
    s32 tile_mask;
    s32 state_flags;
    s32 tile_x;
    s32 tile_y;
    void *tile_x_ptr;

    entity->action_id = ACTOR_STATE_RANDOM_WARP;
    entity->action_phase = 0;
    entity->action_callback.handler = NULL;
    entity->action_timer = 0x10;
    entity->action_state_flags |= ACTION_NO_GRAVITY;
    state_flags = entity_state->creature.state_flags | ACTOR_UNAVAILABLE;
    entity_state->creature.state_flags = state_flags;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
    tile_x_ptr = &sprite->tile_x;
    while (select_dungeon_spawn_tile(tile_x_ptr, &sprite->tile_y) < 0) {
        tile_x_ptr = &sprite->tile_x;
    }
    sprite->room_index = find_active_room_at_tile(sprite->tile_x,
        sprite->tile_y);
    refresh_actor_proximity_state(entity_state);
    g_dungeon_status.activity_counts.parts.pending_action_count++;
}
