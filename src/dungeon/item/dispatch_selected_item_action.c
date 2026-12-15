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
s32 dispatch_selected_item_action(ActorRecord *target, DungeonItemEntry *action, s16 action_kind,
    struct DroppedObjectMotionBody *context) {
    ActorRecord *state;
    DungeonItemEntry *item;
    u8 *action_value;
    register u8 *value;
    u8 *text_patch;
    struct DroppedObjectMotionBody *call_context = context;
    u8 *value_arg;
    u8 *result_value;
    u8 item_type;

    if (action_kind == 0xD) {
        return resolve_item_attack(action, call_context);
    }

    state = dungeon_actor_ring_anchor;
    if (target == state) {
        ((PlayerRecord *)state)->pending_item_action = action;
        begin_mode_selected_item_action(state, ((&view_reference_entity)), ((&reference_tile_object)), state);
        action->flags &= (u8)~0x20;
        return 0;
    }

    if ((u32)target <= 0x9FFFFFFF) { /* not the KSEG1 alias of the deferred re-entry */
        ActorRecord *actor = target;

        display_actor_item_status_message(target, action);

        if (feed_actor_restore_mp(actor, entity_action_selectors[actor->species] & 3, 0) == 0) {
            place_actor_item(target, action);
            return 1;
        }
    } else {
        item = state->weapon;
        if (item != 0) {
            if (!(action->flags & 0x20)) {
                ((PlayerRecord *)state)->upgrade_effect_color = 0x202080;
                begin_parameterized_actor_action(state, ((&view_reference_entity)), ((&reference_tile_object)), player_facing_camera_direction_frames, 2);
                action->flags |= 0x20;
                return 0;
            }

            action_value = get_unused_text_buffer();
            value = action_value;
            item_type = item->kind;
            if (item_type == ITEM_KIND_SWORD || (item_type == ITEM_KIND_WAND && item->subtype == ITEM_TRAINED_WAND)) {
                if (!(item->flags & 0x40)) {
                    value = append_item_name_with_affixes(item, action_value);
                    if ((s8)item->amount < 0x63) {
                        item->amount = (u8)(item->amount + 1);
                    }
                    value = append_value_seven_suffix(expand_text_control_codes(weapon_upgrade_lead_text, value));
                    text_patch = value - 2;
                    value = expand_text_control_codes(weapon_upgrade_space_text, value);
                    result_value = append_item_name_with_value(item, value);
                    value_arg = value;
                    value = result_value;
                    copy_fullwidth_vowel_bytes(text_patch, value_arg);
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
