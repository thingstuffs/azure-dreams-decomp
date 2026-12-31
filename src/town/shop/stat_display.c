#include "common.h"
#include "sdk/libc.h"
#include "shared/entity.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/record_ptrs.h"
#include "engine/effect.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/texture/sprite_part_list.h"
#include "engine/util.h"
#include "dungeon/system.h"
#include "slus.h"
#include "town/data.h"
#include "town/shop.h"
#include "town/shop/monster_status/monster_status_display_chains.h"
#include "town/shop/monster_status/player_portrait_and_hp_bar.h"
#include "town/shop/object.h"
#include "town/shop/position.h"
#include "town/shop/stat_display.h"
#include "town/shop/stat_panel.h"

/* The status panel of the player and of a monster: formats compared statistics and fills the display rows, prepares the
 * display entries and draws the panels with the statistics.
 *
 * One original file, proven: nine texts of the disc are each used by two or more of these routines.
 * The name of the file is this project's own: the disc prints none for it. */

/* Displays the player's name and title on the first line and the actor's status on the second. */
void show_player_name_title_and_status(struct ActorRecord *actor, ItemMenuPart **parts) {
    char text[64];

    memcpy(text, status_name_line_prefix_text, 5);
    strcat(text, primary_actor_record->creature.name);
    strcat(text, player_name_title_separator);
    strcat(text, town_monster_tamer_title_label_message);
    strcat(text, stat_text_newline);
    /* linked against the dungeon program; no path to it found in the town */
    strcat(text, select_status_text(actor));
    set_display_entry_text_and_position(parts[PLAYER_PANEL_NAME], text, GLYPH_BASE_STYLE, 71, 136);
}

void set_menu_part_text_at(ItemMenuPart *part, char *text, s32 style, s16 x, s32 y) {
    void *old_text = part->handler;
    if (old_text != NULL) {
        flag_object_for_removal(old_text);
        part->handler = NULL;
    }
    part->position->x = x;
    part->position->y = y;
    part->handler = alloc_parsed_string(text, style);
    part->position->type = MENU_PART_PARSED_STRING;
}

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

#define STATUS_EQUIPMENT_ROWS 3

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

/* Fills in the status display: lays out its parts, then builds its text, the actor's stats and its rows. */
void init_display_entry(ActorRecord *actor, ItemMenuPart **parts, SpritePartCommand *texture) {
    layout_status_parts_with_hp_bar(actor, parts, texture);
    show_player_name_title_and_status(actor, parts);
    format_and_display_entity_stats(actor, parts);
    populate_display_rows(actor, parts);
}

/* On completion, clear both handles, update the cache and upload the texture. Upload the palette only for a nonzero
 * slot. Always clear the image buffer pointer last. */
void complete_display_transfer(ShopFirstCallbackObject *status) {
    s32 table_index;
    RECT rect;
    SpritePartCommand *texture;
    s16 *slot_table;

    if (status->completion_handle != NULL) {
        DrawSync(GPU_SYNC_WAIT);
        slot_table = display_resource_cache_keys;
        table_index = status->slot_index;
        texture = status->texture;
        status->read_handle = NULL;
        status->completion_handle = NULL;
        slot_table[table_index * STATUS_KEY_STRIDE] = status->species_code;
        slot_table[(status->slot_index * STATUS_KEY_STRIDE) + STATUS_KEY_PALETTE] = status->palette_index;

        rect.x = (texture->data.texture.u0 >> 2) + ((texture->tpage << 6) & TPAGE_VRAM_X_MASK);
        rect.y = texture->data.texture.v0 + ((texture->tpage * 0x10) & TPAGE_VRAM_Y_MASK);
        rect.w = texture->data.texture.width >> 2;
        rect.h = texture->data.texture.height;
        LoadImage(&rect, status->image_buffer);
        if (status->slot_index != CACHED_STATUS_PLAYER_SLOT) {
            u16 palette_y;
            s32 palette_index;
            u32 *data_base;

            rect.x = (texture->clut & CLUT_COLUMN_MASK) * 0x10;
            palette_y = texture->clut;
            rect.w = PALETTE_COLORS;
            rect.h = 1;
            palette_y >>= CLUT_Y_SHIFT;
            rect.y = palette_y;

            palette_index = status->palette_index;
            data_base = status->image_buffer;

            LoadImage(&rect, &data_base[palette_index * 8 + 0x80]);
        }
        DrawSync(GPU_SYNC_WAIT);
    }
    status->image_buffer = NULL;
}

/* Place the shared sprites and supplied texture at (-56, 8) and the actor's patterned element icon at (-16, 22). */
void init_three_display_entries(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *texture) {
    s32 entry_offset = 8;

    entries[STATUS_PART_SHARED_SPRITE]->position->x = -56;
    entries[STATUS_PART_SHARED_SPRITE]->position->y = entry_offset;
    entries[STATUS_PART_SHARED_SPRITE]->handler = &status_display_shared_sprite_commands[0];

    entries[STATUS_PART_PICTURE]->position->x = -56;
    entries[STATUS_PART_PICTURE]->position->y = entry_offset;
    entries[STATUS_PART_PICTURE]->handler = texture;

    entries[MONSTER_PANEL_ELEMENT]->position->x = -16;
    entries[MONSTER_PANEL_ELEMENT]->position->y = 22;
    entries[MONSTER_PANEL_ELEMENT]->handler = get_patterned_display_icon(get_actor_element_priority(actor));
}

/* Return the first town status label in town. Elsewhere choose a label from the actor's status. */
char *get_monster_status_label(ActorRecord *actor) {
    if (runtime_dispatch_state.mode != SCENE_CATEGORY_TOWN) {
        /* linked against the dungeon program; no path to it found in the town */
        return select_status_text(actor);
    }
    return shop_mode_one_status_labels[0];
}

/* Display the actor's name and status label together on part 4. */
void draw_formatted_monster_status_text(ActorRecord *actor, ItemMenuPart **display) {
    u8 text[64];

    memcpy(text, status_name_line_prefix_text, 5);
    strcat(text, actor->creature.name);
    strcat(text, monster_status_name_separator_text);
    strcat(text, get_monster_status_label(actor));
    set_display_entry_text_and_position(display[MONSTER_PANEL_NAME], text, GLYPH_BASE_STYLE, 71, 136);
}

/* Gives Kewne for the guide of the first visit and every other species unchanged. */
s32 normalize_monster_status_species_code(s32 species) {
    s32 mapped_value;

    mapped_value = MONSTER_KEWNE;
    if (species != MONSTER_KEWNE_FIRST_VISIT) {
        mapped_value = species;
    }
    return mapped_value;
}

/* Display level, HP, MP, species, experience progress and current attack and defense compared with their base
 * values. */
void draw_entity_stats_panel(ActorRecord *entity, ItemMenuPart **panel) {
    char number_text[0x40];
    char text[0x40];
    const char *species_name;
    s32 text_style;

    memcpy(text, level_line_indent, 5);
    format_int_space_padded(entity->creature.level, 2, number_text);
    convert_string_digits_to_small_glyphs(number_text);
    strcat(text, number_text);
    strcat(text, level_line_break_text);
    strcat(text, hp_label_text);

    format_int_space_padded(entity->creature.hp, 3, number_text);
    strcat(text, number_text);
    strcat(text, stat_pair_separator);

    format_int_space_padded(entity->creature.max_hp, 3, number_text);
    strcat(text, number_text);
    strcat(text, hp_mp_stat_line_separator);

    format_int_space_padded(entity->creature.mp, 3, number_text);
    strcat(text, number_text);
    strcat(text, stat_pair_separator);

    format_int_space_padded(entity->creature.max_mp, 3, number_text);
    strcat(text, number_text);

    set_menu_part_text_at(panel[MONSTER_PANEL_VITALS], text, GLYPH_BASE_STYLE, 108, 152);
    species_name = monster_get_species_name_text(normalize_monster_status_species_code(entity->creature.species));
    text_style = GLYPH_BASE_STYLE;
    if (entity->creature.town_monster_slot >= TOWN_MONSTER_FREE_THRESHOLD) {
        text_style = GLYPH_REDUCED_STYLE;
    }
    set_display_entry_text_and_position(panel[MONSTER_PANEL_SPECIES], species_name, text_style, 104, 152);
    set_menu_part_text_at(panel[STATUS_PART_STAT_LABELS], attack_defense_labels, GLYPH_BASE_STYLE, 72, 184);
    set_menu_part_text_at(panel[MONSTER_PANEL_GAUGE], format_gauge_text(text, entity), GLYPH_BASE_STYLE, 72, 200);
    set_menu_part_text_at(panel[STATUS_PART_STAT_VALUES], format_compared_stat_pairs(text, entity), GLYPH_BASE_STYLE,
                          72, 184);
}
