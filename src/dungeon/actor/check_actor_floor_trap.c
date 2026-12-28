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


/* Springs the hidden trap on the actor's tile if the actor has MP and is in the player's room or within 6 tiles;
 * returns 0 when it does, else 1. */
s16 check_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *target)
{
    SpriteFrameState *player;
    DungeonGlobalStatus *dungeon_state;
    DungeonItemEntry *entries;
    s32 entry_index;
    s32 result;
    s32 cost;
    s8 adjustment;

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

    entry_index = find_entry_at_tile_coordinates(sprite->tile_x,
                                  sprite->tile_y,
                                  target->creature.ground_height);
    result = 1;
    if (entry_index >= 0) {
        entries = floor_objects;
        if (!(entries[entry_index].flags & TRAP_HIDDEN)) {
            return 1;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            adjustment = target->creature.movement_queue_state;
            if (adjustment > 0) {
                cost = adjustment - (u16)target->creature.action_param;
                entry_index = (u16)dungeon_state->activity_counts.parts.pending_movement_count;
                entry_index -= cost;
                dungeon_state->activity_counts.parts.pending_movement_count = entry_index;
                target->creature.movement_queue_state = 0;
            }
        }

        update_actor_status_and_mp(target);
        begin_actor_floor_trap_action(sprite, target);
        result = 0;
    }
    return result;
}
