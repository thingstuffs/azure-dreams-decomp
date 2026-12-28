#include "sdk/libc.h"
/* Format compared object statistics and populate display rows. */
#include "town/shop/stat_display.h"
#include "engine/menu.h"
#include "engine/text.h"
#include "engine/effect.h"
#include "town/shop.h"

/* Builds a formatted marker string for the object's value, including an odd remainder. */
char *format_gauge_text(char *text, ActorRecord *actor)
{
    s16 fill;
    u8 format_buf[64];
    s32 i;

    memcpy(text, stat_gauge_text_prefix, sizeof(stat_gauge_text_prefix));
    strcat(text, uint_to_dec_str(1, format_buf));
    fill = calc_gauge_fill(actor);
    for (i = 0; i < fill / 2; i++) {
        strcat(text, stat_gauge_full_unit_marker);
    }
    if (fill & 1) {
        strcat(text, stat_gauge_half_unit_marker);
    }
    strcat(text, stat_gauge_text_suffix);
    strcat(text, uint_to_dec_str(0, format_buf));
    return text;
}

/* Return 0 if equal, 3 if left is greater, or 4 if left is less. */
s32 compare_values_to_display_code(s32 left, s32 right) {
    s32 result;

    result = 0;
    if (left != right) {
        result = 3;
        if (left < right) {
            result = 4;
        }
    }
    return result;
}

/* Formats two pairs of stat values with comparison indicators. */
char *format_compared_stat_pairs(char *text, ActorRecord *actor) {
    char format_buf[12];
    s32 first_indicator;
    s32 second_indicator;

    memcpy(text, compared_stats_text_prefix, sizeof(compared_stats_text_prefix));
    first_indicator = compare_values_to_display_code(actor->creature.base_attack, actor->creature.current_attack);
    if (first_indicator != 0) {
        strcat(text, stat_text_format_separator);
        strcat(text, uint_to_dec_str(first_indicator, format_buf));
    }
    strcat(text, compared_attack_value_prefix);
    format_int_space_padded(actor->creature.current_attack, 3, format_buf);
    strcat(text, format_buf);
    strcat(text, stat_text_format_separator);
    strcat(text, uint_to_dec_str(0, format_buf));
    strcat(text, attack_defense_value_separator);
    second_indicator = compare_values_to_display_code(actor->creature.base_defense, actor->creature.current_defense);
    if (second_indicator != 0) {
        strcat(text, stat_text_format_separator);
        strcat(text, uint_to_dec_str(second_indicator, format_buf));
    }
    format_int_space_padded(actor->creature.current_defense, 3, format_buf);
    strcat(text, format_buf);
    strcat(text, stat_text_format_separator);
    strcat(text, uint_to_dec_str(0, format_buf));
    strcat(text, stat_text_newline);
    strcat(text, &stat_value_default_prefix_text);
    format_int_space_padded(actor->creature.base_attack, 3, format_buf);
    strcat(text, format_buf);
    strcat(text, attack_defense_value_separator);
    format_int_space_padded(actor->creature.base_defense, 3, format_buf);
    strcat(text, format_buf);
    return text;
}

/* Format and display numeric stats and descriptive text. */
void format_and_display_entity_stats(ActorRecord *actor, ItemMenuPart **panels) {
    u8 digits[64];
    u8 text[64];

    memcpy(text, level_line_indent, 5);

    format_int_space_padded(actor->creature.level, 2, digits);
    convert_string_digits_to_small_glyphs(digits);
    strcat(text, digits);
    strcat(text, level_line_break_text);
    strcat(text, hp_label_text);

    format_int_space_padded(actor->creature.hp, 3, digits);
    strcat(text, digits);
    strcat(text, stat_pair_separator);

    format_int_space_padded(actor->creature.max_hp, 3, digits);
    strcat(text, digits);

    set_menu_part_text_at(panels[4], text, 0, 0x6C, 0x98);
    set_menu_part_text_at(panels[19], attack_defense_labels, 0, 0x48,
                  0xB8);
    set_menu_part_text_at(panels[5],
                  format_gauge_text(text, actor), 0, 0x48, 0xC0);
}

/* Collect equipped items and the player's additional display item. */
void collect_selected_record_values(DungeonItemEntry **output, ActorRecord *actor) {
    DungeonItemEntry **write_ptr;
    DungeonItemEntry *extra_value;
    DungeonItemEntry *first_value;
    DungeonItemEntry *second_value;

    write_ptr = output;
    first_value = actor->creature.weapon;
    if (first_value != 0) {
        write_ptr[0] = first_value;
        write_ptr += 1;
    }
    second_value = actor->creature.shield;
    if (second_value != 0) {
        write_ptr[0] = second_value;
        write_ptr += 1;
    }
    if (actor == primary_actor_record) {
        extra_value = ((PlayerRecord *)primary_actor_record)->additional_display_item;
        if (extra_value != 0) {
            write_ptr[0] = extra_value;
        }
    }
}

/* Formats a nonzero signed value into text, using default text for zero. */
u8 *format_optional_signed_value(DungeonItemEntry *item, u8 *text) {
    s8 value;

    memcpy(text, stat_value_default_prefix_text, 4);
    value = item->amount;
    if (value != 0) {
        text[0] = value > 0 ? 0x6B : 0x6C;
        format_int_space_padded(item->amount >= 0 ? item->amount : -item->amount,
                      2, text + 1);
        convert_string_digits_to_small_glyphs(text);
    }
    return text;
}

/* Populate up to three display rows with entry text and positioned icons. */
void populate_display_rows(struct ActorRecord *actor, ItemMenuPart **display) {
    struct {
        DungeonItemEntry *entries[3];
        s32 pad_0C;
        u8 detail_text[16];
        s32 text_style;
    } scratch;
    s32 row_index;
    DungeonItemEntry *entry;
    DungeonItemEntry *entry_info;
    ItemMenuPartPosition *icon;
    ItemMenuPart **row_display;

    row_display = display;
    bzero(scratch.entries, 0xC);
    collect_selected_record_values(scratch.entries, actor);
    row_index = 0;
    for (; row_index < 3; row_index++) {
        row_display = display + row_index;
        entry = scratch.entries[row_index];
        if (entry == NULL) {
            break;
        }
        set_display_entry_text_and_position(row_display[6], get_item_label_and_text_style(entry, &scratch.text_style), scratch.text_style, 0x58, 0xD8 + row_index * 0x10);
        set_menu_part_text_at(row_display[9], format_optional_signed_value(scratch.entries[row_index], scratch.detail_text), 0, 0xA0, 0xD8 + row_index * 0x10);
        entry_info = scratch.entries[row_index];
        row_display[12]->handler = lookup_item_category_mapped_value(entry_info->kind, entry_info->subtype);
        row_display[12]->position->x = -0x30;
        icon = row_display[12]->position;
        icon->y = 0x66 + row_index * 0x10;
    }
}
