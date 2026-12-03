#include "dungeon/menu/state.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"



#include "m2c_compat.h"
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
extern s32 resolve_item_attack(struct DungeonItemEntry *, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"

/*
 * Routes type 0xD actions to linked-state processing and player actions to the pending item
 * handler. Other targets receive item messages and feeding or placement handling before the
 * pending action is cleared.
 */
s32 identify_selected_item(ActorRecord *entity, DungeonItemEntry *action_id, s16 action_type, s32 action_arg) {
    DungeonMenuItemSelection *entity_state;
    void *message_pos;
    void *saved_message_pos;

    if (action_type == 0xD) {
        return resolve_item_attack(action_id, action_arg);
    }

    if (entity == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)entity)->pending_item_action = action_id;
        begin_mode_selected_item_action(entity, ((&view_reference_entity)), ((&reference_tile_object)), entity);
        return 0;
    }

    if ((u32)entity <= 0x9FFFFFFF) {
        display_actor_item_status_message(entity, action_id);
        if (feed_actor_restore_mp(entity, entity_action_selectors[entity->species] & 3, action_id) == 0) {
            place_actor_item(entity, action_id);
            return 1;
        }
    } else {
        message_pos = get_unused_text_buffer();
        entity_state = (DungeonMenuItemSelection *)&reference_tile_object.selected_item;
        saved_message_pos = message_pos;
        message_pos = expand_text_control_codes(identify_item_middle_text, append_item_name_with_value(entity_state->secondary_item, message_pos));
        entity_state->secondary_item->flags &= 0x7F;
        unmark_selected_item(entity_state->secondary_item);
        clear_byte_and_advance(expand_text_control_codes(identify_item_exclamation_text, append_item_name_with_value(entity_state->secondary_item, message_pos)));
        display_text_with_fullwidth_adjustment(saved_message_pos);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(action_id);
    return 1;
}
