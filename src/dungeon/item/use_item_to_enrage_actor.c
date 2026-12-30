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

/* Uses an anger item: the player's use is deferred (returns 0). A monster that eats it may become angry; one that
 * refuses it drops it. */
s32 use_item_to_enrage_actor(ActorRecord *actor, DungeonItemEntry *item, s16 action_type) {
    void *message;
    void *message_end;

    if (actor == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(actor)) {
        show_item_feeding_or_hit_message(actor, item, action_type);
        if (feed_actor_restore_mp(actor,
                                  (species_feed_gains[actor->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                                  NULL) == 0) {
            place_actor_item(actor, item);
            return 1;
        }
    }
    /*
     * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 when
     * insertion fails. This nonzero test suppresses feedback for success in slot 0 and gives
     * it for failure (-1). try_apply_confusion_status uses the correct nonnegative success
     * test.
     */
    if ((set_or_clear_actor_status_slot(actor, STATUS_ANGER, 96) << 16) != 0) {
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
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
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
