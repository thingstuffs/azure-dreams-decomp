#include "shared/item_ids.h"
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

#include "shared/dungeon_floor.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"
#include "dungeon/item/effect.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"


/* Applies an item effect, selects its amount, and displays the result. */
s32 use_item_to_heal_hp(ActorRecord *actor, DungeonItemEntry *payload, s16 effect_arg) {
    s16 effect_state;
    s32 amount;
    s16 remaining;
    u8 counter;
    void *message_handle;
    u16 *kind_flags;

    effect_state = 0;
    if (actor == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)actor)->pending_item_action = payload;
        begin_deferred_item_action(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }
    if ((u32)actor < KSEG1_BASE) {
        display_item_status_message(actor, payload, effect_arg);
        kind_flags = entity_action_selectors;
        if (feed_actor_restore_mp(actor, (kind_flags[actor->species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(actor, payload);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0x20E020, actor);
    amount = (generate_random_value() & 7) + 0x20;
    if (amount >= 0x100) {
        amount = 0xFF;
    }
    actor->hp_delta = amount;
    if (actor->hp == actor->max_hp) {
        effect_state = -1;
        if (payload->subtype == ITEM_MEDICINAL_HERB_MAX_HP) {
            counter = actor->level_max_hp;
            if (counter < 0xFFU) {
                actor->level_max_hp = counter + 1;
                apply_entity_effects(actor);
            }
            actor->hp_delta = 1;
            effect_state = 1;
        }
    } else {
        remaining = actor->max_hp - actor->hp;
        if (remaining < amount) {
            amount = remaining;
        }
        actor->hp_delta = amount;
    }

    if (cap_pending_actor_value_delta(actor) != 0) {
        s32 display_mode;

        display_mode = POPUP_HP_RESTORED;
        if (effect_state > 0) {
            display_mode = POPUP_FLASHING | POPUP_HP_RESTORED;
        }
        create_actor_value_popup(display_mode, actor, actor->hp_delta, 1);
    }
    if (actor->flags14 & ACTOR_PARTY_MEMBER) {
        message_handle = get_unused_text_buffer();
        if (effect_state > 0) {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_period[0], format_fullwidth_decimal(actor->hp_delta, expand_text_control_codes(&healing_item_full_hp_bonus_lead_text[0],
                append_entity_display_text(actor, message_handle)))));
        } else if (effect_state == 0) {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_period[0], format_fullwidth_decimal(actor->hp_delta, expand_text_control_codes(&healing_item_recovery_lead_text[0],
                append_entity_display_text(actor, message_handle)))));
        } else {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_fallback_message[0], message_handle));
        }
        display_text_with_fullwidth_adjustment(message_handle);
    }
    clear_item_slot(payload);

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
