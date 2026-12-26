#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status_ids.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"


/* Defer the item for the player or try feeding it; otherwise anger the target and show the enrage message. */
s32 use_item_to_enrage_actor(ActorRecord *actor, DungeonItemEntry *action, s16 action_type) {
    void *message;
    void *message_end;

    if (actor == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)actor)->pending_item_action = action;
        begin_deferred_item_action(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }
    if ((u32)actor < KSEG1_BASE) {
        display_item_status_message(actor, action, action_type);
        if (feed_actor_restore_mp(actor, (entity_action_selectors[actor->species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(actor, action);
            return 1;
        }
    }
    /*
     * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 when
     * insertion fails. This nonzero test suppresses feedback for success in slot 0 and gives
     * it for failure (-1). try_apply_confusion_status uses the correct nonnegative success
     * test.
     */
    if ((set_or_clear_actor_status_slot(actor, STATUS_ANGER, 0x60) << 16) != 0) {
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            message = get_unused_text_buffer();
            message_end = append_entity_display_text(actor, message);
            message_end = expand_text_control_codes(enrage_party_member_message, message_end);
        } else {
            message = get_unused_text_buffer();
            message_end = message;
            message_end = expand_text_control_codes(enrage_other_actor_message, message_end);
        }
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message);
    }
    clear_item_slot(action);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
