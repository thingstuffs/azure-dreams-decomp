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

/* effect_state selects the HP item popup and recovery message. */
enum HealItemResult {
    HEAL_ITEM_ALREADY_FULL = -1, /* HP is full and the item gives no bonus. Show the fallback message */
    HEAL_ITEM_RECOVERY = 0, /* Missing HP come back; above this the maximum rises */
    HEAL_ITEM_MAX_HP_BONUS = 1, /* Try to raise maximum HP and flash the bonus popup */
};

/* Queue 32 to 39 HP up to the amount missing. At full HP, the max-HP herb raises the level's HP limit by one up to
 * 255 and requests one HP. */
s32 use_item_to_heal_or_raise_max_hp(ActorRecord *actor, DungeonItemEntry *item, s16 action_type) {
    s16 effect_state;
    s32 amount;
    s16 remaining;
    u8 level_max_hp;
    u8 *message_start;
    u16 *selector_table;

    effect_state = HEAL_ITEM_RECOVERY;
    if (actor == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(actor)) {
        show_item_feeding_or_hit_message(actor, item, action_type);
        selector_table = species_feed_gains;
        if (feed_actor_restore_mp(
                actor, (selector_table[actor->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) == 0) {
            place_actor_item(actor, item);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0x20E020, actor);
    amount = (generate_random_value() & 7) + 0x20;
    if (amount >= ACTOR_STAT_LIMIT) {
        amount = ACTOR_STAT_MAX;
    }
    actor->creature.hp_delta = amount;
    if (actor->creature.hp == actor->creature.max_hp) {
        effect_state = HEAL_ITEM_ALREADY_FULL;
        if (item->subtype == ITEM_MEDICINAL_HERB_MAX_HP) {
            level_max_hp = actor->creature.level_max_hp;
            if (level_max_hp < ACTOR_STAT_MAX) {
                actor->creature.level_max_hp = level_max_hp + 1;
                apply_entity_effects(&actor->creature);
            }
            actor->creature.hp_delta = 1;
            effect_state = HEAL_ITEM_MAX_HP_BONUS;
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
        if (effect_state > HEAL_ITEM_RECOVERY) {
            display_mode = POPUP_FLASHING | POPUP_HP_RESTORED;
        }
        create_actor_value_popup(display_mode, actor, actor->creature.hp_delta, POPUP_SHRINK_OUT);
    }
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        message_start = get_unused_text_buffer();
        if (effect_state > HEAL_ITEM_RECOVERY) {
            clear_byte_and_advance(expand_text_control_codes(
                &healing_item_period[0],
                format_fullwidth_decimal(actor->creature.hp_delta,
                                         expand_text_control_codes(&healing_item_full_hp_bonus_lead_text[0],
                                                                   append_entity_display_text(actor, message_start)))));
        } else if (effect_state == HEAL_ITEM_RECOVERY) {
            clear_byte_and_advance(expand_text_control_codes(
                &healing_item_period[0],
                format_fullwidth_decimal(actor->creature.hp_delta,
                                         expand_text_control_codes(&healing_item_recovery_lead_text[0],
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
