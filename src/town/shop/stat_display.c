#include "sdk/libc.h"
/* Format compared object statistics and populate display rows.
 * Evidence: proven (string literals).
 * town/engine#g1058 J1[800892C0,800892C8,800892CC,800892F0,800892FC,80089304,80089324,8008933C,80089340]
 * B2@0x8008929c; B2@0x80089ae8; partial span, complete TU edges unknown.
 */
#include "town/shop/stat_display.h"
#include "engine/menu.h"
#include "engine/text.h"
#include "engine/effect.h"
#include "town/shop.h"

/* Builds a formatted marker string for the object's value, including an odd remainder. */
void *format_gauge_text(void *output, void *object)
{
    u32 value;
    s32 pair_test;
    s16 count;
    u32 marker_page;
    u8 format_buf[64];
    s32 pair_count;
    s32 pair_index;

    *(Text5 *)output = stat_gauge_text_prefix;
    strcat(output, func_8004E634(1, format_buf));
    value = calc_gauge_fill(object);
    count = value;
    pair_test = (s16)value / 2;
    pair_index = 0;
    if (pair_test > 0) {
        marker_page = 0x80090000;
        pair_count = pair_test;
        do {
            strcat(output, (void *)(marker_page - 0x6D1C));
            pair_index++;
        } while (pair_index < pair_count);
    }
    value = count & 1;
    if (value) {
        strcat(output, stat_gauge_half_unit_marker);
    }
    strcat(output, stat_gauge_text_suffix);
    strcat(output, func_8004E634(0, format_buf));
    return output;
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
void *format_compared_stat_pairs(void *text, ActorRecord *stats) {
    s32 format_buf[3];
    s32 first_indicator;
    s32 second_indicator;
    Vec3s *prefix;

    prefix = &compared_stats_text_prefix;
    *(Vec3s *)text = *prefix;
    first_indicator = compare_values_to_display_code(stats->base_attack, stats->current_attack);
    if (first_indicator != 0) {
        strcat(text, stat_text_format_separator);
        strcat(text, func_8004E634(first_indicator, (char *)(&format_buf)));
    }
    strcat(text, compared_attack_value_prefix);
    func_8004E5A0(stats->current_attack, 3, (char *)(&format_buf));
    strcat(text, &format_buf);
    strcat(text, stat_text_format_separator);
    strcat(text, func_8004E634(0, (char *)(&format_buf)));
    strcat(text, attack_defense_value_separator);
    second_indicator = compare_values_to_display_code(stats->base_defense, stats->current_defense);
    if (second_indicator != 0) {
        strcat(text, stat_text_format_separator);
        strcat(text, func_8004E634(second_indicator, (char *)(&format_buf)));
    }
    func_8004E5A0(stats->current_defense, 3, (char *)(&format_buf));
    strcat(text, &format_buf);
    strcat(text, stat_text_format_separator);
    strcat(text, func_8004E634(0, (char *)(&format_buf)));
    strcat(text, stat_text_newline);
    strcat(text, &D_80089304);
    func_8004E5A0(stats->base_attack, 3, (char *)(&format_buf));
    strcat(text, &format_buf);
    strcat(text, attack_defense_value_separator);
    func_8004E5A0(stats->base_defense, 3, (char *)(&format_buf));
    strcat(text, &format_buf);
    return text;
}

/* Format and display numeric stats and descriptive text. */
void format_and_display_entity_stats(ActorRecord *stats, ItemMenuPart **panels) {
    u8 digits[64];
    u8 text[64];

    memcpy(text, level_line_indent, 5);

    func_8004E5A0(stats->level, 2, digits);
    remap_flagged_string_bytes(digits);
    strcat(text, digits);
    strcat(text, level_line_break_text);
    strcat(text, hp_label_text);

    func_8004E5A0(stats->hp, 3, digits);
    strcat(text, digits);
    strcat(text, stat_pair_separator);

    func_8004E5A0(stats->max_hp, 3, digits);
    strcat(text, digits);

    set_storage_entry_text(panels[4], text, 0, 0x6C, 0x98);
    set_storage_entry_text(panels[19], attack_defense_labels, 0, 0x48,
                  0xB8);
    set_storage_entry_text(panels[5],
                  format_gauge_text(text, stats), 0, 0x48, 0xC0);
}

/* Collect equipped items and the player's additional display item. */
void collect_selected_record_values(DungeonItemEntry **output, ActorRecord *record) {
    DungeonItemEntry **write_ptr;
    DungeonItemEntry *extra_value;
    DungeonItemEntry *first_value;
    DungeonItemEntry *second_value;

    write_ptr = output;
    first_value = record->weapon;
    if (first_value != 0) {
        write_ptr[0] = first_value;
        write_ptr += 1;
    }
    second_value = record->shield.item;
    if (second_value != 0) {
        write_ptr[0] = second_value;
        write_ptr += 1;
    }
    if (record == &primary_actor_record->actor) {
        extra_value = primary_actor_record->additional_display_item;
        if (extra_value != 0) {
            write_ptr[0] = extra_value;
        }
    }
}

/* Formats a nonzero signed value into text, using default text for zero. */
u8 *format_optional_signed_value(DungeonItemEntry *input, u8 *text) {
    s8 value;

    memcpy(text, D_80089304, 4);
    value = input->amount;
    if (value != 0) {
        text[0] = value > 0 ? 0x6B : 0x6C;
        func_8004E5A0(input->amount >= 0 ? input->amount : -input->amount,
                      2, text + 1);
        remap_flagged_string_bytes(text);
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
        s32 pad_24;
    } scratch;
    s16 icon_y;
    s32 text_y;
    s32 item_data;
    s32 row_index;
    DungeonItemEntry **entry_slot;
    DungeonItemEntry *entry;
    DungeonItemEntry *entry_info;
    ItemMenuPartPosition *icon;
    ItemMenuPart **row_display;

    row_display = display;
    bzero(scratch.entries, 0xC);
    collect_selected_record_values(scratch.entries, actor);
    row_index = 0;
    icon_y = 0x66;
    text_y = 0xD8;
    for (; row_index < 3; row_index++) {
        entry_slot = (DungeonItemEntry **)((s32)(row_index << 2) + (long)&scratch.entries[0]);
        row_display = display + row_index;
        entry = *entry_slot;
        if (entry == NULL) {
            break;
        }
        item_data = select_item_data(entry, &scratch.text_style);
        set_display_entry_text_and_position(row_display[6], item_data, scratch.text_style, 0x58, text_y);
        set_storage_entry_text(row_display[9], format_optional_signed_value(*entry_slot, scratch.detail_text), 0, 0xA0, text_y);
        entry_info = *entry_slot;
        row_display[12]->handler = lookup_item_category_mapped_value(entry_info->kind, entry_info->subtype);
        row_display[12]->position->x = -0x30;
        text_y += 0x10;
        icon = row_display[12]->position;
        icon->y = icon_y;
        icon_y += 0x10;
    }
}
