#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"

#include "shared/dungeon_floor.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"
#include "shared/item_ids.h"

/* Applies a curse-removal item effect and reports changes to equipped items. */
s32 use_item_to_remove_curse(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                             struct DroppedObjectMotionBody *thrown) {
    DungeonItemEntry *equipment;
    void *message_buf;
    s32 uncursed;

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
        if (feed_actor_restore_mp(target,
                                  species_feed_gains[target->creature.species] & FEED_GAIN_MASK,
                                  item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        create_view_color_flash(COLOR_BRIGHT_GRAY, 0);
        play_sound_if_enabled(AUDIO_ITEM_BENEFIT);
        /* BUG: cursed equipment sets the curse effect without a status slot. Clearing the slots of type STATUS_CURSE
         * leaves that effect active; clear the effect flag too. Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html). */
        end_actor_status_effects(target, STATUS_CURSE);

        uncursed = 0;
        equipment = dungeon_player_actor->actor.creature.weapon;
        if (equipment->kind != ITEM_KIND_NONE && (equipment->flags & ITEM_CURSED) != 0) {
            equipment->flags &= ~ITEM_CURSED;
            message_buf = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(uncurse_first_equipment_message,
                                                             append_item_name_with_value(equipment, message_buf)));
            display_text_with_fullwidth_adjustment(message_buf);
            uncursed = 1;
        }

        equipment = dungeon_player_actor->actor.creature.shield;
        if (equipment->kind != ITEM_KIND_NONE && (equipment->flags & ITEM_CURSED) != 0) {
            equipment->flags &= ~ITEM_CURSED;
            message_buf = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(uncurse_second_equipment_message,
                                                             append_item_name_with_value(equipment, message_buf)));
            display_text_with_fullwidth_adjustment(message_buf);
            uncursed = 1;
        }

        if (uncursed == 0) {
            message_buf = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(uncurse_nothing_cursed_message, message_buf));
            display_text_with_fullwidth_adjustment(message_buf);
        }
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
