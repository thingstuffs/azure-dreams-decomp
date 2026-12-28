#include "dungeon/level/floor_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"


#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"

/* Uses the elevator revealing item: sets the floor's elevator flag. A monster eats it instead, and thrown it
 * attacks. */
s32 use_item_to_reveal_elevator(ActorRecord *target, DungeonItemEntry *action_id, s16 action_type,
    struct DroppedObjectMotionBody *action_param)
{
    if (action_type == 13) {
        return resolve_item_attack(action_id, action_param);
    }

    if (target == dungeon_player_actor) {
        ((PlayerRecord *)target)->pending_item_action = action_id;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if ((u32)target < KSEG1_BASE) {
        display_actor_item_status_message(target, action_id);
        if (feed_actor_restore_mp(target,
                          species_feed_gains[target->creature.species] & FEED_GAIN_MASK,
                          action_id) == 0) {
            place_actor_item(target, action_id);
            return 1;
        }
    } else {
        display_formatted_context_message(elevator_reveal_message);
        dungeon_floor_flags |= FLOOR_REVEAL_ELEVATOR;
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(action_id);
    return 1;
}
