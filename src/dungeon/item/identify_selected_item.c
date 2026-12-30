#include "dungeon/menu/state.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/player.h"

/*
 * Uses an identifying item: thrown it attacks, a monster eats it, and on a selected item it identifies it. 0 while
 * deferred for the player.
 */
s32 identify_selected_item(ActorRecord *entity, DungeonItemEntry *item, s16 action_type,
                           struct DroppedObjectMotionBody *thrown) {
    DungeonMenuItemSelection *selection;
    void *message_pos;
    void *saved_message_pos;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        display_actor_item_status_message(entity, item);
        if (feed_actor_restore_mp(entity, species_feed_gains[entity->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
    } else {
        message_pos = get_unused_text_buffer();
        selection = &selected_item_record_alias;
        saved_message_pos = message_pos;
        message_pos = expand_text_control_codes(identify_item_middle_text,
                                                append_item_name_with_value(selection->secondary_item, message_pos));
        selection->secondary_item->flags &= ~ITEM_UNIDENTIFIED;
        unmark_selected_item(selection->secondary_item);
        clear_byte_and_advance(expand_text_control_codes(
            identify_item_exclamation_text, append_item_name_with_value(selection->secondary_item, message_pos)));
        display_text_with_fullwidth_adjustment(saved_message_pos);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
