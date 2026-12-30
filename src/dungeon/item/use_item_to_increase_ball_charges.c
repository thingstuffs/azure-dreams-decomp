#include "dungeon/menu/state.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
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
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"

/* Uses a charging item: adds a charge, up to 99, to the selected ball. A monster eats it instead, and a thrown one
 * attacks. */
s32 use_item_to_increase_ball_charges(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                                      struct DroppedObjectMotionBody *thrown) {
    DungeonMenuItemSelection *selection;
    void *message;
    void *message_end;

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
        if (feed_actor_restore_mp(
                target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, NULL) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        message = get_unused_text_buffer();
        selection = &selected_item_record_alias;
        if (selection->secondary_item->kind == ITEM_KIND_BALL) {
            message_end = expand_text_control_codes(
                ball_charge_gain_suffix_text,
                copy_selected_text_without_terminator(
                    selection->secondary_item,
                    expand_text_control_codes(ball_charge_gain_lead_text, message)));
            play_sound_if_enabled(AUDIO_ITEM_AND_MAP_EFFECT);
            if (selection->secondary_item->amount < 99) {
                selection->secondary_item->amount++;
            }
        } else {
            message_end = expand_text_control_codes(ball_charge_gain_fallback_message, message);
        }
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
