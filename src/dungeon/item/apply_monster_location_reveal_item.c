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


#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"

extern s32 resolve_item_attack(struct DungeonItemEntry *, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"

/* Apply an item to its target and handle action completion. */
s32 apply_monster_location_reveal_item(ActorRecord *target, DungeonItemEntry *item, s16 action_type, s32 source)
{
    if (action_type == 13) {
        return resolve_item_attack(item, source);
    }

    if (target == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)target)->pending_item_action = item;
        begin_mode_selected_item_action(target, ((&view_reference_entity)), ((&reference_tile_object)), target);
        return 0;
    }

    if ((u32)target <= 0x9FFFFFFF) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target,
                          entity_action_selectors[target->species] & 3,
                          item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        display_formatted_context_message(monster_location_reveal_message);
        dungeon_floor_flags |= FLOOR_REVEAL_MONSTERS;
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
