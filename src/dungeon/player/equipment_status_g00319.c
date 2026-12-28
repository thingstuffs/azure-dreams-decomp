#include "shared/dungeon_item_entries.h"
#include "dungeon/player/equipment_status_g00319.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "shared/actor_status_flags.h"
#include "shared/item_ids.h"
#include "dungeon/item.h"

/* Changes equipped items unless blocked, displays the result, and updates actor sprites and palettes. */
void equip_or_remove_weapon(ActorRecord *actor, DungeonItemEntry *item) {
    s32 value;
    void *result_value;
    s32 item_index;
    s16 tail_index;
    s16 state;
    s32 item_flags;
    u8 *text_end;
    DungeonItemEntry *current_item;
    DungeonItemEntry *selected_item;
    u8 *head_c;
    u8 *head_b;
    u8 head_b_value;

    selected_item = item;
    result_value = 0;
    state = 0;
    if (selected_item != NULL) {
        if (selected_item->kind == ITEM_KIND_SWORD && selected_item->subtype >= ITEM_TROLL_SWORD) {
            play_sound_if_enabled(AUDIO_REFUSED);
            result_value = get_unused_text_buffer();
            text_end = append_item_name_with_value(selected_item, expand_text_control_codes(weapon_cannot_equip_mid_text, append_entity_display_text(actor, write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, result_value))));
            clear_byte_and_advance(expand_text_control_codes(weapon_cannot_equip_suffix_text, text_end));
            display_text_with_fullwidth_adjustment(result_value);
            return;
        }
        selected_item = register_item_object_in_free_slot(selected_item, equip_bag_full_lead_text, equip_bag_full_suffix_text, 0);
        if (selected_item == NULL) {
            return;
        }
    }

    current_item = actor->creature.weapon;
    if (current_item != NULL) {
        value = current_item->flags;
        if (value & ITEM_CURSED) {
            play_sound_if_enabled(AUDIO_CURSE);
            result_value = get_unused_text_buffer();
            text_end = append_item_name_with_value(current_item, write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, result_value));
            clear_byte_and_advance(expand_text_control_codes(weapon_cursed_remove_blocked_suffix_text, text_end));
            display_text_with_fullwidth_adjustment(result_value);
            return;
        }
        current_item->flags = value & ~ITEM_IN_USE;
        actor_direction_sprites = unequipped_actor_sprite_sources;
        if (current_item == selected_item) {
            selected_item = NULL;
        }
        state = 1;
    }

    if (selected_item != NULL) {
        item_flags = selected_item->flags;
        item_index = selected_item->subtype;
        selected_item->flags = item_flags & ~ITEM_UNIDENTIFIED;
        result_value = get_unused_text_buffer();
        clear_byte_and_advance(expand_text_control_codes(weapon_equipped_suffix_text, append_item_name_with_value(selected_item, write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, result_value))));
        display_text_with_fullwidth_adjustment(result_value);
        actor_direction_sprites = equipped_actor_sprite_sources;
        tail_index = 0x70A;
        if (selected_item->flags & ITEM_CURSED) {
            actor->creature.state_flags |= ACTOR_CURSED;
            play_sound_if_enabled(tail_index);
            result_value = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(weapon_cursed_equip_suffix_text, append_item_name_with_value(selected_item, result_value)));
            display_text_with_fullwidth_adjustment(result_value);
        }
        selected_item->flags |= ITEM_IN_USE;
    } else {
        if (state != 0) {
            result_value = get_unused_text_buffer();
            text_end = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, result_value);
            text_end = append_item_name_with_value(actor->creature.weapon, text_end);
            text_end = expand_text_control_codes(weapon_unequipped_suffix_text, text_end);
            clear_byte_and_advance(text_end);
            display_text_with_fullwidth_adjustment(result_value);
        }
        head_c = weapon_accuracy_table;
        actor->creature.accuracy = head_c[0];
        head_b = weapon_attack_bonus_table;
        head_b_value = head_b[0];
        item_index = 0;
        actor->creature.attack_bonus = head_b_value;
    }
    actor->creature.weapon = selected_item;
    play_sound_if_enabled(0x508);
    tail_index = item_index;
    /* BUG: process_dungeon_menu_selection unequips with a null item, so selected_item is null here and retail
     * reads its kind through address 1 (kind is at +1). Harmless on the console: the low 64 KB is mapped kernel
     * RAM, so the load does not fault and the byte selects the wand or weapon table for index 0. */
    if (selected_item->kind == ITEM_KIND_WAND) {
        actor->creature.accuracy = wand_accuracy_table[tail_index];
        actor->creature.attack_bonus = wand_attack_bonus_table[tail_index];
        if (tail_index == 0) {
            clear_alternate_texture_regions(1);
            return;
        }
        load_wand_palette(tail_index);
    } else {
        actor->creature.accuracy = weapon_accuracy_table[tail_index];
        actor->creature.attack_bonus = weapon_attack_bonus_table[tail_index];
        if (tail_index == 0) {
            clear_alternate_texture_regions(1);
            return;
        }
        load_default_object_palette(tail_index);
    }
    if (item_index == 0) {
        clear_alternate_texture_regions(1);
    }
}

/* Equips a shield, or takes off the worn one if given nothing or that same shield, unless it is cursed; shows
 * messages and sets the defense bonus. */
void equip_or_remove_shield(ActorRecord *actor, DungeonItemEntry *requested_item)
{
    DungeonItemEntry *item;
    DungeonItemEntry *equipped_item;
    s32 item_flags;
    s16 item_id;
    s32 had_equipped;
    u8 *text_end;
    void *state;
    s16 equipped;

    item = requested_item;
    equipped = 0;

    if (item != 0) {
        item = register_item_object_in_free_slot(item, equip_bag_full_lead_text, equip_bag_full_suffix_text, 0);
        if (item == 0) {
            return;
        }
    }

    equipped_item = actor->creature.shield;
    if (equipped_item != 0) {
        item_flags = equipped_item->flags;
        if (item_flags & ITEM_CURSED) {
            play_sound_if_enabled(AUDIO_CURSE);
            state = get_unused_text_buffer();
            text_end = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, state);
            text_end = append_item_name_with_value(equipped_item, text_end);
            text_end = expand_text_control_codes(shield_cursed_remove_blocked_suffix_text, text_end);
            clear_byte_and_advance(text_end);
            display_text_with_fullwidth_adjustment(state);
            return;
        }
        equipped_item->flags = item_flags & ~ITEM_IN_USE;
        if (equipped_item == item) {
            item = 0;
        }
        equipped = 1;
    }

    had_equipped = equipped;
    if (item != 0) {
        item->flags &= ~ITEM_UNIDENTIFIED;
        item_id = item->subtype;
        state = get_unused_text_buffer();
        text_end = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, state);
        text_end = append_item_name_with_value(item, text_end);
        text_end = expand_text_control_codes(shield_equipped_suffix_text, text_end);
        clear_byte_and_advance(text_end);
        display_text_with_fullwidth_adjustment(state);

        if (item->flags & ITEM_CURSED) {
            actor->creature.state_flags |= ACTOR_CURSED;
            play_sound_if_enabled(AUDIO_CURSE);
            state = get_unused_text_buffer();
            text_end = append_item_name_with_value(item, state);
            text_end = expand_text_control_codes(shield_cursed_equip_suffix_text, text_end);
            clear_byte_and_advance(text_end);
            display_text_with_fullwidth_adjustment(state);
        }

        item->flags |= ITEM_IN_USE;
    } else {
        item_id = 0;
        if (had_equipped != 0) {
            state = get_unused_text_buffer();
            text_end = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, state);
            text_end = append_item_name_with_value(actor->creature.shield, text_end);
            text_end = expand_text_control_codes(shield_unequipped_suffix_text, text_end);
            clear_byte_and_advance(text_end);
            display_text_with_fullwidth_adjustment(state);
        }

    }

    actor->creature.shield = item;
    play_sound_if_enabled(0x508);
    actor->creature.defense_bonus = shield_defense_bonus_table[item_id];
    if (item_id != 0) {
        load_equipment_change_palette(item_id);
        return;
    }
    clear_alternate_texture_regions(0);
}
