#include "engine/entity/effect_slots.h"
#include "shared/game_state.h"
#include "dungeon/system.h"
#include "dungeon/system/random_range.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
#include "dungeon/effect.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/state.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/item_ids.h"
#include "shared/record_ptrs.h"
#include "shared/spell_ids.h"
#include "shared/audio_commands.h"

#define ITEM_BYTE_FLAGS 3

/* Applies the extra effects of an attack's spell and of the attacker's wand, such as blindness, paralysis, healing,
 * coins or a magic bind. */
s32 apply_weapon_hit_effects(s16 spell_id, ActorRecord *target, ActorRecord *caster) {
    s16 defeated;
    s32 hp_after_hit;
    u8 *message_start;
    u8 *item_bytes;
    u8 *text_cursor;
    s16 weapon_spell_id;
    s32 drain_hp;
    s16 popup_hp;
    s16 base_duration;
    DungeonItemEntry *equipped_item;
    s16 roll;
    s16 subtype;
    weapon_spell_id = get_weapon_spell_id(spell_id);
    hp_after_hit = target->creature.hp + target->creature.hp_delta;
    defeated = hp_after_hit < 1;
    if (weapon_spell_id != SPELL_NONE) {
        switch (weapon_spell_id) {
        case SPELL_DEAWALL:
        case SPELL_DEAMIRROR:
            if (!defeated) {
                roll = generate_random_value();
                base_duration = (dungeon_player_actor->actor.tail.player.attack_spell_variant >> 2) + 16;
                if (roll_blind_effect(target, dungeon_player_actor->actor.tail.player.attack_spell_variant + 0x80,
                                      base_duration + (roll & 3)) != 0) {
                    message_start = get_unused_text_buffer();
                    text_cursor =
                        expand_text_control_codes(dungeon_attached_effect_magic_blind_lead_message, message_start);
                    text_cursor = append_entity_display_text(target, text_cursor);
                    text_cursor = expand_text_control_codes(attached_effect_status_suffix_text, text_cursor);
                    text_cursor = clear_byte_and_advance(text_cursor);
                    display_text_with_fullwidth_adjustment(message_start);
                }
            }
            break;
        case SPELL_DEOWALL:
        case SPELL_DEOMIRROR:
            if (!(defeated || (target->creature.state_flags & ACTOR_PARALYZED))) {
                roll = generate_random_value();
                base_duration = (dungeon_player_actor->actor.tail.player.attack_spell_variant >> 2) + 2;
                if (roll_paralysis_effect(target, dungeon_player_actor->actor.tail.player.attack_spell_variant + 0x80,
                                          base_duration + (roll & 3)) != 0) {
                    message_start = get_unused_text_buffer();
                    text_cursor =
                        expand_text_control_codes(dungeon_attached_effect_magic_paralyze_lead_message, message_start);
                    text_cursor = append_entity_display_text(target, text_cursor);
                    text_cursor = expand_text_control_codes(attached_effect_period, text_cursor);
                    text_cursor = clear_byte_and_advance(text_cursor);
                    display_text_with_fullwidth_adjustment(message_start);
                }
            }
            break;
        }
    }

    equipped_item = caster->creature.weapon;

    if (equipped_item == NULL) {
        return 0;
    }
    if (equipped_item->kind != ITEM_KIND_WAND) {
        return 0;
    }
    subtype = equipped_item->subtype;
    switch (subtype) {
    case ITEM_LIFE_WAND:
        drain_hp = -(target->creature.hp_delta >> 3);

        popup_hp = drain_hp;
        if (popup_hp == 0) {
            return 0;
        }
        caster->creature.hp_delta += drain_hp;
        create_actor_value_popup(POPUP_HP_RESTORED, caster, popup_hp, POPUP_SHRINK_OUT);
        return 0;
    case ITEM_PARALYZE_WAND:
        if (defeated || (target->creature.state_flags & ACTOR_PARALYZED)) {
            return 0;
        }
        if (roll_paralysis_effect(target, 8, 8) == 0) {
            return 0;
        }
        play_sound_if_enabled(AUDIO_SPECIAL_SUCCESS);
        message_start = get_unused_text_buffer();
        text_cursor = expand_text_control_codes(dungeon_attached_effect_wand_paralyze_lead_message, message_start);
        text_cursor = append_entity_display_text(target, text_cursor);
        text_cursor = expand_text_control_codes(attached_effect_status_suffix_text, text_cursor);
        text_cursor = clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        return 0;
    case ITEM_MONEY_WAND: {
        s32 low; /* The random range bounds are kept in the separate locals low and high to match the original. */
        s32 high;
        if (!defeated) {
            return 0;
        }
        item_bytes = &target->creature.carried_item.subtype;
        if (item_bytes[1] != ITEM_KIND_NONE) {
            return 0;
        }
        if ((generate_random_value() & 3) != 0) {
            return 0;
        }
        item_bytes[1] = ITEM_KIND_COIN;
        if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER) && (current_dungeon_floor < 0xC)) {
            low = 0x10;
            high = 0x18;
            item_bytes[0] = ITEM_COPPER_COIN;
            item_bytes[2] = random_dungeon_range_16(low, high);
            item_bytes[ITEM_BYTE_FLAGS] = COIN_VALUE_UNITS;
        } else if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER) && (current_dungeon_floor < 0x16)) {
            low = 0x50;
            high = 0x78;
            item_bytes[0] = ITEM_SILVER_COIN;
            item_bytes[2] = random_dungeon_range_16(low, high);
            item_bytes[ITEM_BYTE_FLAGS] = COIN_VALUE_UNITS;
        } else {
            target->creature.carried_item.subtype = ITEM_GOLD_COIN;
            item_bytes[2] = random_dungeon_range_16(0x10, 0x18);
            item_bytes[ITEM_BYTE_FLAGS] = COIN_VALUE_TENS;
        }
        return 0;
    }
    case ITEM_SEAL_WAND:
        if (defeated) {
            return 0;
        }
        if (get_entity_effect_value(&target->creature, STATUS_MAGIC_BIND) != 0) {
            return 0;
        }
        if ((generate_random_value() & 7) != 0) {
            return 0;
        }
        if (set_or_clear_actor_status_slot(target, STATUS_MAGIC_BIND, 16) < 0) {
            return 0;
        }
        play_sound_if_enabled(AUDIO_SPECIAL_SUCCESS);
        message_start = get_unused_text_buffer();
        text_cursor = expand_text_control_codes(dungeon_attached_effect_wand_block_lead_message, message_start);
        text_cursor = append_entity_display_text(target, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_attached_effect_magic_blocked_tail_message, text_cursor);
        text_cursor = clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        return 0;
    }
    return 0;
}
