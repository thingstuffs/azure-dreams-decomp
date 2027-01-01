#include "frontend/card/slot_details.h"
#include "sdk/libc.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

#define DEV_DETAIL_ICON_COUNT 0xA

/* Build the selected slot's text fields and position its status icons. */
void card_build_selected_slot_details(CardDevSlotDetails *panel) {
    u8 text_buf[64];
    s16 number_buf[8];
    s16 time_buf[4];
    s16 icon_x;
    void **icon_cursor;
    void **inactive_icon;
    s32 icon_index;
    void *icon_data;
    s32 bit_one;
    s16 icon_y;
    u32 hours;
    u32 mins;
    u32 minute_quotient;
    u32 secs;
    u32 second_quotient;
    u8 *slot_text;
    u8 *detail_text;
    u8 *money_glyphs;
    u8 *time_text;
    u8 *count_text;
    u8 *footer_text;
    CardMenuDisplayNode *widget;

    u8 *footer_buf;
    void **icon_table;

    widget = &panel->entries[CARD_DETAIL_TITLE]->display;
    card_server_format_fullwidth_decimal(panel->selected_slot + 1, text_buf);
    card_server_strcat(text_buf, card_slot_title_separator_text);
    card_server_strcat(text_buf, card_slot_header_cache[panel->selected_slot].player_name);
    slot_text = panel->text_buffers[CARD_TEXT_TITLE];
    card_server_decode_fullwidth_text(slot_text, text_buf, CARD_TEXT_NORMAL);
    widget->draw_commands = slot_text;
    widget->block->fields.x = 169;
    widget->block->fields.y = 272;
    widget = &panel->entries[CARD_DETAIL_FIXED_TEXT]->display;
    memcpy(text_buf, card_slot_details_text_source, 0x2A);
    card_server_decode_fullwidth_text(panel->text_buffers[CARD_TEXT_FIXED], text_buf, CARD_TEXT_NORMAL);
    widget->draw_commands = panel->text_buffers[CARD_TEXT_FIXED];
    widget->block->fields.x = 188;
    widget->block->fields.y = 272;
    if (card_slot_header_cache[panel->selected_slot].saved_mode.dev_dungeon_save_marker != 0) {
        widget = &panel->entries[CARD_DETAIL_FLOOR]->display;
        card_server_strcpy(text_buf, card_slot_extra_detail_prefix_strings[0]);
        card_server_format_fullwidth_decimal(card_slot_header_cache[panel->selected_slot].dungeon_floor, number_buf);
        card_server_strcat(text_buf, number_buf);
        card_server_strcat(text_buf, card_slot_extra_detail_suffix_text);
        detail_text = panel->text_buffers[CARD_TEXT_FLOOR];
        card_server_decode_fullwidth_text(detail_text, text_buf, CARD_TEXT_NORMAL);
        widget->draw_commands = detail_text;
        widget->block->fields.x = 188;
        widget->block->fields.y = 320;
    }
    widget = &panel->entries[CARD_DETAIL_MONEY]->display;
    card_server_format_int_space_padded(card_slot_header_cache[panel->selected_slot].saved_money, CARD_MONEY_DIGITS,
                                        text_buf);
    card_server_convert_string_digits_to_small_glyphs(text_buf);
    money_glyphs = panel->text_buffers[CARD_TEXT_MONEY];
    card_server_build_positioned_text_glyphs(money_glyphs, text_buf, CARD_TEXT_NORMAL);
    widget->draw_commands = money_glyphs;
    widget->block->fields.x = 320;
    widget->block->fields.y = 272;
    widget = &panel->entries[CARD_DETAIL_PLAY_TIME]->display;
    card_server_uint_to_dec_str(card_slot_header_cache[panel->selected_slot].play_frames, text_buf);
    hours = card_slot_header_cache[panel->selected_slot].play_frames / 216000;
    card_server_format_int_space_padded(hours, 3, text_buf);
    card_server_strcat(text_buf, card_dev_play_time_separator_text);
    mins = card_slot_header_cache[panel->selected_slot].play_frames / 3600;
    minute_quotient = mins / 3600;
    card_server_format_int_zero_padded(mins - minute_quotient * 3600, 2, time_buf);
    card_server_strcat(text_buf, time_buf);
    card_server_strcat(text_buf, card_dev_play_time_separator_text);
    secs = card_slot_header_cache[panel->selected_slot].play_frames / 60;
    second_quotient = secs / 60;
    card_server_format_int_zero_padded(secs - second_quotient * 60, 2, time_buf);
    card_server_strcat(text_buf, time_buf);
    card_server_convert_string_digits_to_small_glyphs(text_buf);
    time_text = panel->text_buffers[CARD_TEXT_PLAY_TIME];
    card_server_build_positioned_text_glyphs(time_text, text_buf, CARD_TEXT_NORMAL);
    widget->draw_commands = time_text;
    widget->block->fields.x = 327;
    widget->block->fields.y = 288;
    widget = &panel->entries[CARD_DETAIL_TOWER_COUNT]->display;
    card_server_format_int_space_padded(card_slot_header_cache[panel->selected_slot].tower_entry_count, 4, text_buf);
    card_server_convert_string_digits_to_small_glyphs(text_buf);
    count_text = panel->text_buffers[CARD_TEXT_TOWER_COUNT];
    card_server_build_positioned_text_glyphs(count_text, text_buf, CARD_TEXT_NORMAL);
    widget->draw_commands = count_text;
    widget->block->fields.x = 242;
    widget->block->fields.y = 288;
    widget = &panel->entries[CARD_DETAIL_FOOTER]->display;
    memcpy(text_buf, card_slot_details_footer_source, 3);
    footer_buf = text_buf;
    card_server_convert_string_digits_to_small_glyphs(footer_buf);
    footer_text = panel->text_buffers[CARD_TEXT_FOOTER];
    card_server_build_positioned_text_glyphs(footer_text, footer_buf, CARD_TEXT_NORMAL);
    icon_index = 0;
    bit_one = 1;
    icon_table = card_slot_status_icon_payloads.active;
    inactive_icon = &card_slot_status_icon_payloads.inactive;
    icon_y = 176;
    icon_x = 56;
    icon_cursor = icon_table;
    widget->draw_commands = footer_text;
    widget->block->fields.x = 384;
    widget->block->fields.y = 304;
    do {
        widget = &panel->entries[CARD_DETAIL_FIRST_ICON + icon_index]->display;
        if ((bit_one << icon_index) & card_slot_header_cache[panel->selected_slot].icon_flags) {
            icon_data = *icon_cursor;
        } else {
            icon_data = *inactive_icon;
        }
        icon_cursor += 1;
        widget->draw_commands = icon_data;
        icon_index += 1;
        widget->block->fields.x = icon_x;
        widget->block->fields.y = icon_y;
        icon_x += 16;
    } while (icon_index < DEV_DETAIL_ICON_COUNT);
}
