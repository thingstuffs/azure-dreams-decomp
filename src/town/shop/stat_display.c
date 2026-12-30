#include "sdk/libc.h"
/* Format compared object statistics and populate display rows. */
#include "town/shop/stat_display.h"
#include "engine/menu.h"
#include "engine/text.h"
#include "engine/effect.h"
#include "town/shop.h"
#include "town/shop/object.h"

#define STATUS_EQUIPMENT_ROWS 3

/* Build the experience gauge with one full marker per two units of progress and a half marker for an odd unit. */
char *format_gauge_text(char *text, ActorRecord *actor) {
    s16 fill;
    u8 format_buf[64];
    s32 i;

    memcpy(text, stat_gauge_text_prefix, sizeof(stat_gauge_text_prefix));
    strcat(text, uint_to_dec_str(GLYPH_LABEL_STYLE, format_buf));
    fill = compute_gauge_fill(actor);
    for (i = 0; i < fill / 2; i++) {
        strcat(text, stat_gauge_full_unit_marker);
    }
    if (fill & 1) {
        strcat(text, stat_gauge_half_unit_marker);
    }
    strcat(text, stat_gauge_text_suffix);
    strcat(text, uint_to_dec_str(GLYPH_BASE_STYLE, format_buf));
    return text;
}

/* Return 0 if equal, 3 if left is greater, or 4 if left is less. */
s32 compare_values_to_display_code(s32 left, s32 right) {
    s32 result;

    result = STAT_UNCHANGED;
    if (left != right) {
        result = STAT_DECREASED;
        if (left < right) {
            result = STAT_INCREASED;
        }
    }
    return result;
}

/* Show current attack and defense with indicators for changes from base, followed by the two base values on a new
 * line. */
char *format_compared_stat_pairs(char *text, ActorRecord *actor) {
    char format_buf[12];
    s32 attack_code;
    s32 defense_code;

    memcpy(text, compared_stats_text_prefix, sizeof(compared_stats_text_prefix));
    attack_code = compare_values_to_display_code(actor->creature.base_attack, actor->creature.current_attack);
    if (attack_code != STAT_UNCHANGED) {
        strcat(text, stat_text_format_separator);
        strcat(text, uint_to_dec_str(attack_code, format_buf));
    }
    strcat(text, compared_attack_value_prefix);
    format_int_space_padded(actor->creature.current_attack, 3, format_buf);
    strcat(text, format_buf);
    strcat(text, stat_text_format_separator);
    strcat(text, uint_to_dec_str(GLYPH_BASE_STYLE, format_buf));
    strcat(text, attack_defense_value_separator);
    defense_code = compare_values_to_display_code(actor->creature.base_defense, actor->creature.current_defense);
    if (defense_code != STAT_UNCHANGED) {
        strcat(text, stat_text_format_separator);
        strcat(text, uint_to_dec_str(defense_code, format_buf));
    }
    format_int_space_padded(actor->creature.current_defense, 3, format_buf);
    strcat(text, format_buf);
    strcat(text, stat_text_format_separator);
    strcat(text, uint_to_dec_str(GLYPH_BASE_STYLE, format_buf));
    strcat(text, stat_text_newline);
    strcat(text, stat_value_default_prefix_text);
    format_int_space_padded(actor->creature.base_attack, 3, format_buf);
    strcat(text, format_buf);
    strcat(text, attack_defense_value_separator);
    format_int_space_padded(actor->creature.base_defense, 3, format_buf);
    strcat(text, format_buf);
    return text;
}

/* Display level, current and maximum HP, the attack and defense labels and the experience gauge. */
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

    set_menu_part_text_at(panels[PLAYER_PANEL_VITALS], text, GLYPH_BASE_STYLE, 108, 152);
    set_menu_part_text_at(panels[STATUS_PART_STAT_LABELS], attack_defense_labels, GLYPH_BASE_STYLE, 72,
                          184);
    set_menu_part_text_at(panels[PLAYER_PANEL_GAUGE],
                          format_gauge_text(text, actor), GLYPH_BASE_STYLE, 72, 192);
}

/* Collect equipped items and the player's additional display item. */
void collect_selected_record_values(DungeonItemEntry **output, ActorRecord *actor) {
    DungeonItemEntry **write_ptr;
    DungeonItemEntry *additional_item;
    DungeonItemEntry *weapon;
    DungeonItemEntry *shield;

    write_ptr = output;
    weapon = actor->creature.weapon;
    if (weapon != NULL) {
        write_ptr[0] = weapon;
        write_ptr += 1;
    }
    shield = actor->creature.shield;
    if (shield != NULL) {
        write_ptr[0] = shield;
        write_ptr += 1;
    }
    if (actor == primary_actor_record) {
        additional_item = ((PlayerRecord *)primary_actor_record)->additional_display_item;
        if (additional_item != NULL) {
            write_ptr[0] = additional_item;
        }
    }
}

/* Formats a nonzero signed value into text, using default text for zero. */
u8 *format_optional_signed_value(DungeonItemEntry *item, u8 *text) {
    s8 amount;

    memcpy(text, stat_value_default_prefix_text, 4);
    amount = item->amount;
    if (amount != 0) {
        text[0] = amount > 0 ? GLYPH_SMALL_PLUS : GLYPH_SMALL_MINUS;
        format_int_space_padded(item->amount >= 0 ? item->amount : -item->amount,
                                2, text + 1);
        convert_string_digits_to_small_glyphs(text);
    }
    return text;
}

/* Populate up to three display rows with entry text and positioned icons. */
void populate_display_rows(struct ActorRecord *actor, ItemMenuPart **display) {
    struct {
        DungeonItemEntry *entries[STATUS_EQUIPMENT_ROWS];
        s32 pad_0C;
        u8 detail_text[16];
        s32 text_style;
    } equipment_rows;
    s32 row_index;
    DungeonItemEntry *entry;
    DungeonItemEntry *entry_info;
    ItemMenuPartPosition *icon;
    ItemMenuPart **row_display;

    row_display = display;
    bzero(equipment_rows.entries, 0xC);
    collect_selected_record_values(equipment_rows.entries, actor);
    row_index = 0;
    for (; row_index < STATUS_EQUIPMENT_ROWS; row_index++) {
        row_display = display + row_index;
        entry = equipment_rows.entries[row_index];
        if (entry == NULL) {
            break;
        }
        set_display_entry_text_and_position(row_display[PLAYER_PANEL_ITEM_NAMES],
                                            get_item_label_and_text_style(entry, &equipment_rows.text_style),
                                            equipment_rows.text_style, 88, 216 + row_index * 16);
        set_menu_part_text_at(
            row_display[PLAYER_PANEL_ITEM_VALUES],
            format_optional_signed_value(equipment_rows.entries[row_index], equipment_rows.detail_text),
            GLYPH_BASE_STYLE, 160, 216 + row_index * 16);
        entry_info = equipment_rows.entries[row_index];
        row_display[PLAYER_PANEL_ITEM_ICONS]->handler =
            get_item_icon(entry_info->kind, entry_info->subtype);
        row_display[PLAYER_PANEL_ITEM_ICONS]->position->x = -48;
        icon = row_display[PLAYER_PANEL_ITEM_ICONS]->position;
        icon->y = 102 + row_index * 16;
    }
}
