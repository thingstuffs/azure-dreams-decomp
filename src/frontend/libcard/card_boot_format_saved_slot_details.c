#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/town.h"
#include "engine/util.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "frontend/card.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "main/data.h"

enum { CARD_BOOT_ICON_COUNT = 8 };
enum { BOOT_TOWER_COUNT_DIGITS = 3 };



/* The boot detail panel limits the displayed hours and tower visits to three digits. */
enum BootDetailFieldLimit {
    BOOT_DETAIL_FIELD_MAX = 0x3E7, /* Display this value when hours or visits exceed three digits */
    BOOT_DETAIL_FIELD_LIMIT = 0x3E8, /* Use the actual count below this threshold and show 999 otherwise */
};

/* Builds and positions saved-slot text, play time and eight icons from the selected card record. */
void card_boot_format_saved_slot_details(CardBootSlotDetails *panel) {
    char textBuffer[256];
    char numberBuffer[16];
    s32 icon_x;
    void **icon_cursor;
    s32 totalMinutes;
    s32 hours;
    s32 capped_hours;
    s32 icon_index;
    u32 tower_entry_count;
    u32 capped_count;
    u32 first_icon_bit;
    s32 icon_y;
    s32 total_seconds;
    CardSaveSlot *recordBase;
    CardSaveSlot *slot_records;
    SpritePartTexture *title_glyphs;
    SpritePartTexture *blank_glyphs;
    SpritePartTexture *floor_glyphs;
    SpritePartTexture *money_glyphs;
    SpritePartTexture *time_glyphs;
    SpritePartTexture *entry_count_glyphs;
    SpritePartTexture *building_glyphs;
    CardSlotNumberText *number_text;
    CardChoiceDisplayNode *assetSlot;
    void **icon_table;
    void *icon;

    assetSlot = panel->pointers[CARD_DETAIL_TITLE];
    format_fullwidth_decimal(panel->selected_slot + 1, textBuffer);
    strcat(textBuffer, card_slot_name_label_message);
    strcat(textBuffer, card_save_slot_metadata[panel->selected_slot].title);
    title_glyphs = panel->text_buffers[CARD_TEXT_TITLE];
    decode_fullwidth_text(title_glyphs, textBuffer, GLYPH_LABEL_STYLE);
    assetSlot->draw_commands = title_glyphs;
    assetSlot->block->fields.x = 0xA8;
    assetSlot->block->fields.y = 0x110;
    assetSlot = panel->pointers[CARD_DETAIL_FIXED_TEXT];
    strcpy(textBuffer, card_boot_saved_slot_detail_blank_text);
    blank_glyphs = panel->text_buffers[CARD_TEXT_FIXED];
    decode_fullwidth_text(blank_glyphs, textBuffer, GLYPH_LABEL_STYLE);
    assetSlot->draw_commands = blank_glyphs;
    assetSlot->block->fields.x = 0xA0;
    assetSlot->block->fields.y = 0x110;
    recordBase = card_save_slot_metadata;
    if (recordBase[panel->selected_slot].saved_mode.parts.dungeon_save_marker != 0) {
        number_text = &card_slot_detail_number_affixes;
        assetSlot = panel->pointers[CARD_DETAIL_FLOOR];
        strcpy(textBuffer, number_text->prefix);
        format_fullwidth_decimal(recordBase[panel->selected_slot].dungeon_floor, numberBuffer);
        strcat(textBuffer, numberBuffer);
        strcat(textBuffer, number_text->suffix);
        floor_glyphs = panel->text_buffers[CARD_TEXT_FLOOR];
        decode_fullwidth_text(floor_glyphs, textBuffer, GLYPH_LABEL_STYLE);
        assetSlot->draw_commands = floor_glyphs;
        assetSlot->block->fields.x = 0xB8;
        assetSlot->block->fields.y = 0x140;
    }
    assetSlot = panel->pointers[CARD_DETAIL_MONEY];
    format_int_space_padded(recordBase[panel->selected_slot].saved_money, CARD_MONEY_DIGITS, textBuffer);
    convert_string_digits_to_small_glyphs(textBuffer);
    money_glyphs = panel->text_buffers[CARD_TEXT_MONEY];
    build_positioned_text_glyphs(money_glyphs, textBuffer, GLYPH_LABEL_STYLE);
    assetSlot->draw_commands = money_glyphs;
    assetSlot->block->fields.x = 0x148;
    assetSlot->block->fields.y = 0x110;
    total_seconds = (recordBase + panel->selected_slot)->play_frames / 60;
    assetSlot = panel->pointers[CARD_DETAIL_PLAY_TIME];
    hours = total_seconds / 3600;
    capped_hours = BOOT_DETAIL_FIELD_MAX;
    if (hours < BOOT_DETAIL_FIELD_LIMIT) {
        capped_hours = hours;
    }
    format_int_space_padded(capped_hours, 3, textBuffer);
    strcat(textBuffer, card_play_time_separator_text);
    totalMinutes = total_seconds / 60;
    format_int_zero_padded(totalMinutes - (hours * 0x3C), 2, numberBuffer);
    strcat(textBuffer, numberBuffer);
    strcat(textBuffer, card_play_time_separator_text);
    format_int_zero_padded(total_seconds - (totalMinutes * 0x3C), 2, numberBuffer);
    strcat(textBuffer, numberBuffer);
    convert_string_digits_to_small_glyphs(textBuffer);
    time_glyphs = panel->text_buffers[CARD_TEXT_PLAY_TIME];
    build_positioned_text_glyphs(time_glyphs, textBuffer, GLYPH_LABEL_STYLE);
    assetSlot->draw_commands = time_glyphs;
    assetSlot->block->fields.x = 0x150;
    assetSlot->block->fields.y = 0x120;
    tower_entry_count = recordBase[panel->selected_slot].tower_entry_count;
    assetSlot = panel->pointers[CARD_DETAIL_TOWER_COUNT];
    capped_count = BOOT_DETAIL_FIELD_MAX;
    if (tower_entry_count < BOOT_DETAIL_FIELD_LIMIT) {
        capped_count = tower_entry_count;
    }
    format_int_space_padded(capped_count, BOOT_TOWER_COUNT_DIGITS, textBuffer);
    convert_string_digits_to_small_glyphs(textBuffer);
    entry_count_glyphs = panel->text_buffers[CARD_TEXT_TOWER_COUNT];
    build_positioned_text_glyphs(entry_count_glyphs, textBuffer, GLYPH_LABEL_STYLE);
    assetSlot->draw_commands = entry_count_glyphs;
    assetSlot->block->fields.x = 0x100;
    assetSlot->block->fields.y = 0x120;
    assetSlot = panel->pointers[CARD_DETAIL_FOOTER];
    format_int_space_padded(recordBase[panel->selected_slot].saved_building_total, 2, textBuffer);
    convert_string_digits_to_small_glyphs(textBuffer);
    building_glyphs = panel->text_buffers[CARD_TEXT_FOOTER];
    build_positioned_text_glyphs(building_glyphs, textBuffer, GLYPH_LABEL_STYLE);
    icon_index = 0;
    slot_records = recordBase;
    icon_table = card_slot_detail_icon_words;
    first_icon_bit = 1;
    icon_y = 0xB0;
    icon_x = 0x34;
    icon_cursor = icon_table;
    assetSlot->draw_commands = building_glyphs;
    assetSlot->block->fields.x = 0x188;
    assetSlot->block->fields.y = 0x130;
    do {
        assetSlot = panel->pointers[CARD_DETAIL_FIRST_ICON + icon_index];
        if (slot_records[panel->selected_slot].icon_flags & (first_icon_bit << icon_index)) {
            icon = *icon_cursor;
        } else {
            icon = icon_table[8];
        }
        icon_cursor += 1;
        icon_index += 1;
        assetSlot->draw_commands = icon;
        assetSlot->block->fields.x = icon_x;
        assetSlot->block->fields.y = icon_y;
        icon_x += 0x10;
    } while (icon_index < CARD_BOOT_ICON_COUNT);
}
