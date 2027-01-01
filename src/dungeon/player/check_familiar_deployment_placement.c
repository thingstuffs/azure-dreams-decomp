#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "dungeon/player.h"

#include "dungeon/player/familiar_record_entry.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "shared/monster_ids.h"

/* Check a familiar change: return 3 if the one to send out is out of action, 1 if there is no room, 2 if the deployed
 * one is lost; else end carrying and return 0. */
s16 check_familiar_deployment_placement(PlayerRecord *actor, ObjectPosition *unused_position,
                                        struct SpriteFrameState *sprite, s16 *out_x, s16 *out_y,
                                        DungeonItemEntry *item) {
    s16 next_y;
    s16 saved_x;
    s16 saved_y;
    s16 next_x;
    s16 probe_result;
    s32 direction;
    s32 blocked_result;
    ActorRecord *actor_base;
    ActorRecord *carried_object;
    ActorRecord *familiar;

    actor_base = &actor->actor;
    if (item != NULL) {
        FamiliarRecord *record = familiar_record_slots[item->flags & FAMILIAR_RECORD_MASK];

        blocked_result = 3;
        if (record->state_flags & ACTOR_OUT_OF_ACTION) {
            return blocked_result;
        }
        direction = FACING_DIRECTION(actor->actor.creature.facing);
        next_x = sprite->tile_x + dir_step_x[direction];
        next_y = sprite->tile_y + dir_step_y[direction];
        probe_result = find_valid_nearby_position(NULL, next_x, next_y, out_x, out_y);
        if (probe_result == 0) {
            return 1;
        }
        if (actor->actor.creature.state_flags & ACTOR_CARRYING) {
            carried_object = actor->carried_or_pushed_object;
            /* Read the species as signed. A dropped item has species -1. */
            if (carried_object != NULL && (s8)carried_object->creature.species > MONSTER_PLAYER) {
                saved_x = *out_x;
                saved_y = *out_y;
                set_tile_flags_or_count_occupant(saved_x, saved_y, TILE_BLOCKED);
                probe_result = find_valid_nearby_position(NULL, next_x, next_y, out_x, out_y);
                update_map_cell_flags_with_item_limit(saved_x, saved_y, TILE_BLOCKED);
                if (probe_result == 0) {
                    return 1;
                }
            }
        }
    }
    familiar = actor->actor.tail.player.familiars[actor_base->creature.action_param];
    if ((familiar != NULL) && !(familiar->creature.state_flags & ACTOR_PLAYER_AWARE)) {
        return 2;
    }
    clear_player_linked_action_flags();
    return 0;
}
