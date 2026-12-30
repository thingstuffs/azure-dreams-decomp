#include "shared/dungeon_item_entries.h"
#include "dungeon/player/equip_or_remove_weapon_or_shield.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "shared/actor_status_flags.h"
#include "shared/item_ids.h"
#include "dungeon/item.h"

/* Changes equipped items unless blocked, displays the result, and updates actor sprites and palettes. */
void equip_or_remove_weapon(ActorRecord *actor, DungeonItemEntry *item) {
    s32 current_flags;
    u8 *message_start;
    s32 item_index;
    s16 sound;
    s16 weapon_index;
    s16 had_equipped;
    s32 item_flags;
    u8 *text_end;
    DungeonItemEntry *current_item;
    DungeonItemEntry *selected_item;
    u8 *accuracy_table;
    u8 *bonus_table;
    u8 attack_bonus;

    selected_item = item;
    message_start = NULL;
    had_equipped = 0;
    if (selected_item != NULL) {
        if (selected_item->kind == ITEM_KIND_SWORD && selected_item->subtype >= ITEM_TROLL_SWORD) {
            play_sound_if_enabled(AUDIO_REFUSED);
            message_start = get_unused_text_buffer();
            text_end = append_item_name_with_value(
                selected_item, expand_text_control_codes(
                                   weapon_cannot_equip_mid_text,
                                   append_entity_display_text(actor, write_text_byte_and_advance(
                                                                         SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start))));
            clear_byte_and_advance(expand_text_control_codes(weapon_cannot_equip_suffix_text, text_end));
            display_text_with_fullwidth_adjustment(message_start);
            return;
        }
        selected_item = register_item_object_in_free_slot(selected_item, equip_bag_full_lead_text,
                                                          equip_bag_full_suffix_text, BAG_SUPPRESS_SUCCESS_MESSAGE);
        if (selected_item == NULL) {
            return;
        }
    }

    current_item = actor->creature.weapon;
    if (current_item != NULL) {
        current_flags = current_item->flags;
        if (current_flags & ITEM_CURSED) {
            play_sound_if_enabled(AUDIO_CURSE);
            message_start = get_unused_text_buffer();
            text_end = append_item_name_with_value(
                current_item, write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start));
            clear_byte_and_advance(expand_text_control_codes(weapon_cursed_remove_blocked_suffix_text, text_end));
            display_text_with_fullwidth_adjustment(message_start);
            return;
        }
        current_item->flags = current_flags & ~ITEM_IN_USE;
        actor_direction_sprites = unequipped_actor_sprite_sources;
        if (current_item == selected_item) {
            selected_item = NULL;
        }
        had_equipped = 1;
    }

    if (selected_item != NULL) {
        item_flags = selected_item->flags;
        item_index = selected_item->subtype;
        selected_item->flags = item_flags & ~ITEM_UNIDENTIFIED;
        message_start = get_unused_text_buffer();
        clear_byte_and_advance(expand_text_control_codes(
            weapon_equipped_suffix_text,
            append_item_name_with_value(selected_item,
                                        write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start))));
        display_text_with_fullwidth_adjustment(message_start);
        actor_direction_sprites = equipped_actor_sprite_sources;
        sound = AUDIO_CURSE;
        if (selected_item->flags & ITEM_CURSED) {
            actor->creature.state_flags |= ACTOR_CURSED;
            play_sound_if_enabled(sound);
            message_start = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(
                weapon_cursed_equip_suffix_text, append_item_name_with_value(selected_item, message_start)));
            display_text_with_fullwidth_adjustment(message_start);
        }
        selected_item->flags |= ITEM_IN_USE;
    } else {
        if (had_equipped != 0) {
            message_start = get_unused_text_buffer();
            text_end = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
            text_end = append_item_name_with_value(actor->creature.weapon, text_end);
            text_end = expand_text_control_codes(weapon_unequipped_suffix_text, text_end);
            clear_byte_and_advance(text_end);
            display_text_with_fullwidth_adjustment(message_start);
        }
        accuracy_table = weapon_accuracy_table;
        actor->creature.accuracy = accuracy_table[0];
        bonus_table = weapon_attack_bonus_table;
        attack_bonus = bonus_table[0];
        item_index = 0;
        actor->creature.attack_bonus = attack_bonus;
    }
    actor->creature.weapon = selected_item;
    play_sound_if_enabled(AUDIO_LANDING);
    weapon_index = item_index;
    /* BUG: process_dungeon_menu_selection unequips with a null item, so selected_item is null here and retail
     * reads its kind through address 1 (kind is at +1). Harmless on the console: the low 64 KB is mapped kernel
     * RAM, so the load does not fault and the byte selects the wand or weapon table for index 0. */
    if (selected_item->kind == ITEM_KIND_WAND) {
        actor->creature.accuracy = wand_accuracy_table[weapon_index];
        actor->creature.attack_bonus = wand_attack_bonus_table[weapon_index];
        if (weapon_index == 0) {
            clear_alternate_texture_regions(TEXTURE_CLEAR_WEAPON);
            return;
        }
        load_wand_palette(weapon_index);
    } else {
        actor->creature.accuracy = weapon_accuracy_table[weapon_index];
        actor->creature.attack_bonus = weapon_attack_bonus_table[weapon_index];
        if (weapon_index == 0) {
            clear_alternate_texture_regions(TEXTURE_CLEAR_WEAPON);
            return;
        }
        load_default_object_palette(weapon_index);
    }
    if (item_index == 0) {
        clear_alternate_texture_regions(TEXTURE_CLEAR_WEAPON);
    }
}

/* Equips a shield, or takes off the worn one if given nothing or that same shield, unless it is cursed; shows
 * messages and sets the defense bonus. */
void equip_or_remove_shield(ActorRecord *actor, DungeonItemEntry *requested_item) {
    DungeonItemEntry *item;
    DungeonItemEntry *equipped_item;
    s32 item_flags;
    s16 item_id;
    s32 had_equipped;
    u8 *text_cursor;
    u8 *message_start;
    s16 equipped;

    item = requested_item;
    equipped = 0;

    if (item != NULL) {
        item = register_item_object_in_free_slot(item, equip_bag_full_lead_text, equip_bag_full_suffix_text,
                                                 BAG_SUPPRESS_SUCCESS_MESSAGE);
        if (item == NULL) {
            return;
        }
    }

    equipped_item = actor->creature.shield;
    if (equipped_item != NULL) {
        item_flags = equipped_item->flags;
        if (item_flags & ITEM_CURSED) {
            play_sound_if_enabled(AUDIO_CURSE);
            message_start = get_unused_text_buffer();
            text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
            text_cursor = append_item_name_with_value(equipped_item, text_cursor);
            text_cursor = expand_text_control_codes(shield_cursed_remove_blocked_suffix_text, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
            return;
        }
        equipped_item->flags = item_flags & ~ITEM_IN_USE;
        if (equipped_item == item) {
            item = NULL;
        }
        equipped = 1;
    }

    had_equipped = equipped;
    if (item != NULL) {
        item->flags &= ~ITEM_UNIDENTIFIED;
        item_id = item->subtype;
        message_start = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
        text_cursor = append_item_name_with_value(item, text_cursor);
        text_cursor = expand_text_control_codes(shield_equipped_suffix_text, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);

        if (item->flags & ITEM_CURSED) {
            actor->creature.state_flags |= ACTOR_CURSED;
            play_sound_if_enabled(AUDIO_CURSE);
            message_start = get_unused_text_buffer();
            text_cursor = append_item_name_with_value(item, message_start);
            text_cursor = expand_text_control_codes(shield_cursed_equip_suffix_text, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        }

        item->flags |= ITEM_IN_USE;
    } else {
        item_id = 0;
        if (had_equipped != 0) {
            message_start = get_unused_text_buffer();
            text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
            text_cursor = append_item_name_with_value(actor->creature.shield, text_cursor);
            text_cursor = expand_text_control_codes(shield_unequipped_suffix_text, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        }
    }

    actor->creature.shield = item;
    play_sound_if_enabled(AUDIO_LANDING);
    actor->creature.defense_bonus = shield_defense_bonus_table[item_id];
    if (item_id != 0) {
        load_equipment_change_palette(item_id);
        return;
    }
    clear_alternate_texture_regions(TEXTURE_CLEAR_SHIELD);
}
