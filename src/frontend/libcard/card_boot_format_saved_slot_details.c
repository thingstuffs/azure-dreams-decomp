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



/* Builds and positions saved-slot text, play time and eight icons from the selected card record. */
void card_boot_format_saved_slot_details(CardFileListPanel *panel) {
    char textBuffer[256];
    char numberBuffer[16];
    s32 coordinate;
    s32 *tableCursor;
    s32 totalMinutes;
    s32 hours;
    s32 value;
    u32 displayValue;
    u32 boundedValue;
    u32 one;
    s32 width;
    s32 scaledTime;
    CardSaveSlot *recordBase;
    u8 (*slot_titles)[0x80];
    CardSaveSlot *loop_base;
    SpritePartTexture *asset0;
    SpritePartTexture *asset1;
    SpritePartTexture *asset2;
    SpritePartTexture *asset3;
    SpritePartTexture *asset4;
    SpritePartTexture *asset5;
    SpritePartTexture *asset6;
    CardSlotNumberText *number_text;
    CardFileListEntry *assetSlot;
    s32 *global_table;

    assetSlot = panel->pointers[4];
    format_fullwidth_decimal(panel->selected_slot + 1, textBuffer);
    strcat(textBuffer, card_slot_name_label_message);
    slot_titles = card_slot_payload;
    strcat(textBuffer, (char *)slot_titles[panel->selected_slot]);
    asset0 = panel->text_buffers[0];
    decode_fullwidth_text(asset0, textBuffer, 1);
    assetSlot->display.payload.data = asset0;
    assetSlot->display.block->fields.x = 0xA8;
    assetSlot->display.block->fields.y = 0x110;
    assetSlot = panel->pointers[5];
    strcpy(textBuffer, card_boot_saved_slot_detail_blank_text);
    asset1 = panel->text_buffers[1];
    decode_fullwidth_text(asset1, textBuffer, 1);
    assetSlot->display.payload.data = asset1;
    assetSlot->display.block->fields.x = 0xA0;
    assetSlot->display.block->fields.y = 0x110;
    recordBase = (CardSaveSlot *)(slot_titles[0] - 0xC);
    if (recordBase[panel->selected_slot].load_marker != 0) {
        number_text = &card_slot_detail_number_affixes;
        assetSlot = panel->pointers[6];
        strcpy(textBuffer, number_text->prefix);
        format_fullwidth_decimal(recordBase[panel->selected_slot].unk_34, numberBuffer);
        strcat(textBuffer, numberBuffer);
        strcat(textBuffer, number_text->suffix);
        asset2 = panel->text_buffers[2];
        decode_fullwidth_text(asset2, textBuffer, 1);
        assetSlot->display.payload.data = asset2;
        assetSlot->display.block->fields.x = 0xB8;
        assetSlot->display.block->fields.y = 0x140;
    }
    assetSlot = panel->pointers[7];
    format_int_space_padded(recordBase[panel->selected_slot].unk_24, 0xA, textBuffer);
    remap_flagged_string_bytes(textBuffer);
    asset3 = panel->text_buffers[3];
    build_positioned_text_glyphs(asset3, textBuffer, 1);
    assetSlot->display.payload.data = asset3;
    assetSlot->display.block->fields.x = 0x148;
    assetSlot->display.block->fields.y = 0x110;
    scaledTime = (recordBase + panel->selected_slot)->play_frames / 60;
    assetSlot = panel->pointers[8];
    hours = scaledTime / 3600;
    value = 0x3E7;
    if (hours < 0x3E8) {
        value = hours;
    }
    format_int_space_padded(value, 3, textBuffer);
    strcat(textBuffer, card_play_time_separator_text);
    totalMinutes = scaledTime / 60;
    format_int_zero_padded(totalMinutes - (hours * 0x3C), 2, numberBuffer);
    strcat(textBuffer, numberBuffer);
    strcat(textBuffer, card_play_time_separator_text);
    format_int_zero_padded(scaledTime - (totalMinutes * 0x3C), 2, numberBuffer);
    strcat(textBuffer, numberBuffer);
    remap_flagged_string_bytes(textBuffer);
    asset4 = panel->text_buffers[4];
    build_positioned_text_glyphs(asset4, textBuffer, 1);
    assetSlot->display.payload.data = asset4;
    assetSlot->display.block->fields.x = 0x150;
    assetSlot->display.block->fields.y = 0x120;
    displayValue = (u32)recordBase[panel->selected_slot].unk_2C;
    assetSlot = panel->pointers[9];
    boundedValue = 0x3E7;
    if (displayValue < 0x3E8U) {
        boundedValue = displayValue;
    }
    format_int_space_padded((s32) boundedValue, 3, textBuffer);
    remap_flagged_string_bytes(textBuffer);
    asset5 = panel->text_buffers[5];
    build_positioned_text_glyphs(asset5, textBuffer, 1);
    assetSlot->display.payload.data = asset5;
    assetSlot->display.block->fields.x = 0x100;
    assetSlot->display.block->fields.y = 0x120;
    assetSlot = panel->pointers[10];
    format_int_space_padded(recordBase[panel->selected_slot].unk_28, 2, textBuffer);
    remap_flagged_string_bytes(textBuffer);
    asset6 = panel->text_buffers[6];
    build_positioned_text_glyphs(asset6, textBuffer, 1);
    value = 0;
    loop_base = recordBase;
    global_table = card_slot_detail_icon_words;
    one = 1;
    width = 0xB0;
    coordinate = 0x34;
    tableCursor = global_table;
    assetSlot->display.payload.data = asset6;
    assetSlot->display.block->fields.x = 0x188;
    assetSlot->display.block->fields.y = 0x130;
    do {
        assetSlot = panel->pointers[11 + value];
        if (loop_base[panel->selected_slot].icon_flags & (one << value)) {
            displayValue = *tableCursor;
        } else {
            displayValue = global_table[8];
        }
        tableCursor += 1;
        value += 1;
        assetSlot->display.payload.word = (s32) displayValue;
        assetSlot->display.block->fields.x = coordinate;
        assetSlot->display.block->fields.y = width;
        coordinate += 0x10;
    } while (value < 8);
}
