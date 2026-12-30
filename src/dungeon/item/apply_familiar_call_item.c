#include "dungeon/actor/actor_page.h"
#include "shared/entity_action_selectors.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/data.h"
#include "dungeon/system.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "engine/scene.h"
#include "dungeon/item/message.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "shared/audio_commands.h"

/* Uses the familiar call item: brings the familiars near the player. A monster eats or drops it instead, and thrown
 * it attacks. */
s32 apply_familiar_call_item(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                             struct DroppedObjectMotionBody *thrown) {
    s32 slot;
    void *message_end;
    void *message_start;
    ActorRecord *slot_entry;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        message_start = get_unused_text_buffer();
        message_end = message_start;
        if ((dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_RED] != NULL) ||
            (dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_BLUE] != NULL)) {
            if (has_enough_available_nodes(4) == 0) {
                return 0;
            }
            for (slot = 0; slot < 2; slot++) {
                slot_entry = dungeon_player_actor->actor.tail.player.familiars[slot];
                if (slot_entry != NULL) {
                    teleport_familiar_near_player(slot_entry, slot);
                }
            }
            message_end = expand_text_control_codes(familiar_call_text, message_end);
            play_sound_if_enabled(AUDIO_ITEM_EFFECT_OR_BOUNCE);
        } else {
            message_end = expand_text_control_codes(familiar_call_text + 0x17, message_start);
        }
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
