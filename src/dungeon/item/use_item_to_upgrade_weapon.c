#include "dungeon/actor/status.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/player.h"



#include "dungeon/player/state.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

#include "dungeon/data.h"

struct DroppedObjectMotionBody;
/* Applies an action to a target or held item and updates the action counter. */
s32 use_item_to_upgrade_weapon(ActorRecord *target, DungeonItemEntry *action, s16 action_kind,
    struct DroppedObjectMotionBody *thrown) {
    ActorRecord *state;
    DungeonItemEntry *item;
    u8 *action_value;
    u8 *value;
    u8 *text_patch;
    u8 *value_arg;
    u8 *result_value;
    u8 item_type;

    if (action_kind == 0xD) {
        return resolve_item_attack(action, thrown);
    }

    state = dungeon_player_actor;
    if (target == state) {
        ((PlayerRecord *)state)->pending_item_action = action;
        begin_mode_selected_item_action(state, &view_reference_entity, &reference_tile_object, state);
        action->flags &= ~ITEM_IN_USE;
        return 0;
    }

    if ((u32)target < KSEG1_BASE) {

        display_actor_item_status_message(target, action);

        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(target, action);
            return 1;
        }
    } else {
        item = state->creature.weapon;
        if (item != 0) {
            if (!(action->flags & ITEM_IN_USE)) {
                ((PlayerRecord *)state)->upgrade_effect_color = 0x202080;
                begin_player_directed_pose(state, &view_reference_entity, &reference_tile_object, player_facing_camera_direction_frames, 2);
                action->flags |= ITEM_IN_USE;
                return 0;
            }

            action_value = get_unused_text_buffer();
            value = action_value;
            item_type = item->kind;
            if (item_type == ITEM_KIND_SWORD || (item_type == ITEM_KIND_WAND && item->subtype == ITEM_TRAINED_WAND)) {
                if (!(item->flags & ITEM_CURSED)) {
                    value = append_item_name_with_affixes(item, action_value);
                    if (item->amount < 0x63) {
                        item->amount++;
                    }
                    value = append_article_a_and_two_sevens(expand_text_control_codes(weapon_upgrade_lead_text, value));
                    text_patch = value - 2;
                    value = expand_text_control_codes(weapon_upgrade_space_text, value);
                    result_value = append_item_name_with_value(item, value);
                    value_arg = value;
                    value = result_value;
                    append_article_n_before_fullwidth_vowel(text_patch, value_arg);
                    value = expand_text_control_codes(weapon_upgrade_period, value);
                } else {
                    value = expand_text_control_codes(weapon_upgrade_cursed_item_message, append_item_name_with_value(item, action_value));
                }
            } else {
                value = expand_text_control_codes(weapon_upgrade_wrong_item_message, append_item_name_with_value(item, value));
            }
            clear_byte_and_advance(value);
            display_text_with_fullwidth_adjustment(action_value);
        } else {
            display_formatted_context_message(weapon_upgrade_no_equipment_message);
        }
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(action);
    return 1;
}
