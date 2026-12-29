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
s32 use_item_to_heal_or_raise_max_hp(ActorRecord *actor, DungeonItemEntry *item, s16 action_type) {
    s16 effect_state;
    s32 amount;
    s16 remaining;
    u8 level_max_hp;
    void *message_start;
    u16 *kind_flags;

    effect_state = 0;
    if (actor == dungeon_player_actor) {
        ((PlayerRecord *)actor)->pending_item_action = item;
        begin_player_eating(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(actor)) {
        show_item_feeding_or_hit_message(actor, item, action_type);
        kind_flags = species_feed_gains;
        if (feed_actor_restore_mp(actor, (kind_flags[actor->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(actor, item);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0x20E020, actor);
    amount = (generate_random_value() & 7) + 0x20;
    if (amount >= 0x100) {
        amount = 0xFF;
    }
    actor->creature.hp_delta = amount;
    if (actor->creature.hp == actor->creature.max_hp) {
        effect_state = -1;
        if (item->subtype == ITEM_MEDICINAL_HERB_MAX_HP) {
            level_max_hp = actor->creature.level_max_hp;
            if (level_max_hp < 0xFFU) {
                actor->creature.level_max_hp = level_max_hp + 1;
                apply_entity_effects(&actor->creature);
            }
            actor->creature.hp_delta = 1;
            effect_state = 1;
        }
    } else {
        remaining = actor->creature.max_hp - actor->creature.hp;
        if (remaining < amount) {
            amount = remaining;
        }
        actor->creature.hp_delta = amount;
    }

    if (cap_hp_delta_at_max_hp(actor) != 0) {
        s32 display_mode;

        display_mode = POPUP_HP_RESTORED;
        if (effect_state > 0) {
            display_mode = POPUP_FLASHING | POPUP_HP_RESTORED;
        }
        create_actor_value_popup(display_mode, actor, actor->creature.hp_delta, 1);
    }
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        message_start = get_unused_text_buffer();
        if (effect_state > 0) {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_period[0], format_fullwidth_decimal(actor->creature.hp_delta, expand_text_control_codes(&healing_item_full_hp_bonus_lead_text[0],
                append_entity_display_text(actor, message_start)))));
        } else if (effect_state == 0) {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_period[0], format_fullwidth_decimal(actor->creature.hp_delta, expand_text_control_codes(&healing_item_recovery_lead_text[0],
                append_entity_display_text(actor, message_start)))));
        } else {
            clear_byte_and_advance(expand_text_control_codes(&healing_item_fallback_message[0], message_start));
        }
        display_text_with_fullwidth_adjustment(message_start);
    }
    clear_item_slot(item);

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
