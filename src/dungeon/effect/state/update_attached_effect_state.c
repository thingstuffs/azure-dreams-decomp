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
/* Applies secondary spell and event-record effects, updating actor status, values, and displayed messages. */
s32 apply_weapon_hit_effects(s16 tile_index, ActorRecord *target, ActorRecord *caster)
{
    s16 blocked;
    s32 total;
    u8 *saved;
    u8 *text;
    s16 code;
    s32 delta;
    s16 amount;
    s16 range;
    DungeonItemEntry *equipped_item;
    s16 value;
    code = get_weapon_spell_id(tile_index);
    total = target->creature.hp + target->creature.hp_delta;
    blocked = total < 1;
    if (code != 0) {
        switch (code) {
        case SPELL_DEAWALL:
        case SPELL_DEAMIRROR:
        {
            if (!blocked) {
                value = generate_random_value();
                range = (dungeon_player_actor->tail.player.attack_spell_variant >> 2) + 0x10;
                if (roll_blind_effect(target, dungeon_player_actor->tail.player.attack_spell_variant + 0x80, range + (value & 3)) != 0) {
                    saved = get_unused_text_buffer();
                    text = expand_text_control_codes(dungeon_attached_effect_magic_blind_lead_message, saved);
                    text = append_entity_display_text(target, text);
                    text = expand_text_control_codes(attached_effect_status_suffix_text, text);
                    text = clear_byte_and_advance(text);
                    display_text_with_fullwidth_adjustment(saved);
                }
            }
            break;
        }
        case SPELL_DEOWALL:
        case SPELL_DEOMIRROR:
        {
            if (!(blocked || (target->creature.state_flags & ACTOR_PARALYZED))) {
                value = generate_random_value();
                range = (dungeon_player_actor->tail.player.attack_spell_variant >> 2) + 2;
                if (roll_paralysis_effect(target, dungeon_player_actor->tail.player.attack_spell_variant + 0x80, range + (value & 3)) != 0) {
                    saved = get_unused_text_buffer();
                    text = expand_text_control_codes(dungeon_attached_effect_magic_paralyze_lead_message, saved);
                    text = append_entity_display_text(target, text);
                    text = expand_text_control_codes(attached_effect_period, text);
                    text = clear_byte_and_advance(text);
                    display_text_with_fullwidth_adjustment(saved);
                }
            }
            break;
        }
        }
    }

    equipped_item = caster->creature.weapon;

    if (equipped_item == 0) {
        return 0;
    }
    if (equipped_item->kind != ITEM_KIND_WAND) {
        return 0;
    }
    value = equipped_item->subtype;
    switch (value) {
    case ITEM_LIFE_WAND:
    {
        delta = -(target->creature.hp_delta >> 3);

        amount = delta;
        if (amount == 0) {
            return 0;
        }
        caster->creature.hp_delta += delta;
        create_actor_value_popup(POPUP_HP_RESTORED, caster, amount, 1);
        return 0;
    }
    case ITEM_PARALYZE_WAND:
    {
        if (blocked || (target->creature.state_flags & ACTOR_PARALYZED)) {
            return 0;
        }
        if (roll_paralysis_effect(target, 8, 8) == 0) {
            return 0;
        }
        play_sound_if_enabled(0x700);
        saved = get_unused_text_buffer();
        text = expand_text_control_codes(dungeon_attached_effect_wand_paralyze_lead_message, saved);
        text = append_entity_display_text(target, text);
        text = expand_text_control_codes(attached_effect_status_suffix_text, text);
        text = clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(saved);
        return 0;
    }
    case ITEM_MONEY_WAND:
    {
        s32 low; /* The random range bounds are kept in the separate locals low and high to match the original. */
        s32 high;
        if (!blocked) {
            return 0;
        }
        saved = &target->creature.carried_item.subtype;
        if (saved[1] != 0) {
            return 0;
        }
        if ((generate_random_value() & 3) != 0) {
            return 0;
        }
        saved[1] = ITEM_KIND_COIN;
        if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER) && (current_dungeon_floor < 0xC)) {
            low = 0x10;
            high = 0x18;
            saved[0] = ITEM_COPPER_COIN;
            saved[2] = random_dungeon_range_16(low, high);
            saved[3] = 0;
        }
        else if ((GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER) && (current_dungeon_floor < 0x16)) {
            low = 0x50;
            high = 0x78;
            saved[0] = ITEM_SILVER_COIN;
            saved[2] = random_dungeon_range_16(low, high);
            saved[3] = 0;
        }
        else {
            target->creature.carried_item.subtype = ITEM_GOLD_COIN;
            saved[2] = random_dungeon_range_16(0x10, 0x18);
            saved[3] = 1;
        }
        return 0;
    }
    case ITEM_SEAL_WAND:
    {
        if (blocked) {
            return 0;
        }
        if (get_entity_effect_value(&target->creature, STATUS_MAGIC_BIND) != 0) {
            return 0;
        }
        if ((generate_random_value() & 7) != 0) {
            return 0;
        }
        if (set_or_clear_actor_status_slot(target, STATUS_MAGIC_BIND, 0x10) < 0) {
            return 0;
        }
        play_sound_if_enabled(0x700);
        saved = get_unused_text_buffer();
        text = expand_text_control_codes(dungeon_attached_effect_wand_block_lead_message, saved);
        text = append_entity_display_text(target, text);
        text = expand_text_control_codes(dungeon_attached_effect_magic_blocked_tail_message, text);
        text = clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(saved);
        return 0;
    }
    }
    return 0;
}
