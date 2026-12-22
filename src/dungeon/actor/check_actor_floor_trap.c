#include "common.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_node.h"


extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/actor/state.h"
#include "shared/object_node_flags.h"


/* Trigger the flagged floor object at the actor's tile when the actor is near the reference tile and has MP; returns zero when it does. */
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
    if (target->mp == 0) {
        return 1;
    }

    entry_index = find_entry_at_tile_coordinates(sprite->tile_x,
                                  sprite->tile_y,
                                  target->ground_height);
    result = 1;
    if (entry_index >= 0) {
        entries = floor_objects;
        if (!(entries[entry_index].flags & 0x80)) {
            return 1;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & 0x1000) {
            adjustment = target->movement_queue_state;
            if (adjustment > 0) {
                cost = adjustment - (u16)target->action_param;
                entry_index = (u16)dungeon_state->activity_counts.parts.pending_movement_count;
                entry_index -= cost;
                dungeon_state->activity_counts.parts.pending_movement_count = entry_index;
                target->movement_queue_state = 0;
            }
        }

        update_actor_status_and_mp(target);
        begin_actor_floor_trap_action(sprite, target);
        result = 0;
    }
    return result;
}
