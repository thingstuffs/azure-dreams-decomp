#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/actor/state.h"
#include "shared/object_node_flags.h"

/* Return 0 after queuing a hidden trap under an actor with MP whose room index matches the player's or whose
 * distance is at most six tiles. Otherwise return 1. */
s16 check_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *target) {
    SpriteFrameState *player;
    DungeonGlobalStatus *dungeon_state;
    DungeonItemEntry *entries;
    s32 trap_index_or_moves;
    s32 no_trap_queued;
    s32 cost;
    s8 queued_moves;

    if (NODE_HEADER(target)->flags & NODE_REMOVE) {
        return 1;
    }
    player = &reference_tile_object;
    if (player->room_index != sprite->room_index && get_tile_chebyshev_distance(player, sprite) >= 7) {
        return 1;
    }
    if (target->creature.mp == 0) {
        return 1;
    }

    trap_index_or_moves = find_floor_object_at_tile_and_height(sprite->tile_x,
                                                               sprite->tile_y,
                                                               target->creature.ground_height);
    no_trap_queued = 1;
    if (trap_index_or_moves >= 0) {
        entries = floor_objects;
        if (!(entries[trap_index_or_moves].flags & TRAP_HIDDEN)) {
            return 1;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            queued_moves = target->creature.movement_queue_state;
            if (queued_moves > 0) {
                cost = queued_moves - (u16)target->creature.action_param;
                trap_index_or_moves = (u16)dungeon_state->activity_counts.parts.pending_movement_count;
                trap_index_or_moves -= cost;
                dungeon_state->activity_counts.parts.pending_movement_count = trap_index_or_moves;
                target->creature.movement_queue_state = 0;
            }
        }

        update_actor_status_and_mp(target);
        begin_actor_floor_trap_action(sprite, target);
        no_trap_queued = 0;
    }
    return no_trap_queued;
}
