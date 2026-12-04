#include "shared/object_node.h"
#include "dungeon/item.h"
#include "shared/entity_action_selectors.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "engine/town.h"
#include "dungeon/effect.h"

#include "m2c_compat.h"
#include "shared/dungeon_floor.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"
#include "dungeon/item/effect.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"


/* Applies an item effect, selects its amount, and displays the result. */
s32 use_random_healing_item(ActorRecord *obj, DungeonItemEntry *payload, s16 effect_arg) {
    s16 effect_state;
    s32 amount;
    s16 remaining;
    u8 counter;
    void *message_handle;
    s32 message_arg;
    const void *message;
    u16 *kind_flags;

    effect_state = 0;
    if (obj == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)obj)->pending_item_action = payload;
        begin_deferred_item_action(obj, ((&view_reference_entity)), ((&reference_tile_object)), obj);
        return 0;
    }
    if ((u32)obj <= 0x9FFFFFFFU) {
        display_item_status_message(obj, payload, effect_arg);
        kind_flags = entity_action_selectors;
        if (feed_actor_restore_mp(obj, ((u32)kind_flags[obj->species] >> 6) & 3, 0) == 0) {
            place_actor_item(obj, payload);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(obj)->position, 0x20E020, obj);
    amount = (generate_random_value() & 7) + 0x20;
    if (amount >= 0x100) {
        amount = 0xFF;
    }
    obj->hp_delta = amount;
    if (obj->hp == obj->max_hp) {
        effect_state = -1;
        if (payload->subtype == 0xF) {
            counter = obj->level_max_hp;
            if (counter < 0xFFU) {
                obj->level_max_hp = counter + 1;
                apply_entity_effects(obj);
            }
            obj->hp_delta = 1;
            effect_state = 1;
        }
    } else {
        remaining = obj->max_hp - obj->hp;
        if (remaining < amount) {
            amount = remaining;
        }
        obj->hp_delta = amount;
    }

    if (cap_pending_actor_value_delta(obj) != 0) {
        s32 display_mode;

        display_mode = 0x10;
        if ((effect_state << 16) > 0) {
            display_mode = 0x8010;
        }
        create_actor_value_popup(display_mode, obj, obj->hp_delta, 1);
    }
    if (obj->flags14 & 0x4000) {
        message_handle = get_unused_text_buffer();
        if (effect_state > 0) {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_period[0], format_fullwidth_decimal(obj->hp_delta, expand_text_control_codes(&healing_item_full_hp_bonus_lead_text[0],
                append_entity_display_text(obj, message_handle)))));
        } else if (effect_state == 0) {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_period[0], format_fullwidth_decimal(obj->hp_delta, expand_text_control_codes(&healing_item_recovery_lead_text[0],
                append_entity_display_text(obj, message_handle)))));
        } else {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_fallback_message[0], message_handle));
        }
        display_text_with_fullwidth_adjustment(message_handle);
    }
    clear_item_slot(payload);
    {
        DungeonGlobalStatus *counter_base;

        counter_base = &g_dungeon_status;
        counter_base->activity_counts.parts.pending_action_count = counter_base->activity_counts.parts.pending_action_count - 1;
    }
    return 1;
}
