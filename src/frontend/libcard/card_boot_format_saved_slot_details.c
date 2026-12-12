#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/town.h"
#include "engine/util.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "frontend/card.h"
#include "sdk/libc.h"
#include "engine/text.h"



/* Builds and positions saved-slot text, play time and eight icons from the selected card record. */
void card_boot_format_saved_slot_details(CardFileListPanel *record) {
    char textBuffer[256];
    char numberBuffer[16];
    s32 coordinate;
    s32 *tableCursor;
    s32 totalMinutes;
    s32 hours;
    s32 elapsedSeconds;
    s32 value;
    u32 displayValue;
    u32 boundedValue;
    u32 one;
    s32 width;
    s32 scaledTime;
    CardSaveSlot *recordBase;
    u8 (*slot_titles)[0x80];
    CardSaveSlot *loop_base;
    u8 *asset0;
    u8 *asset1;
    u8 *asset2;
    u8 *asset3;
    u8 *asset4;
    u8 *asset5;
    u8 *asset6;
    CardSlotNumberText *number_text;
    CardFileListEntry *assetSlot;
    CardSaveSlot *recordData;
    s32 *global_table;

    assetSlot = record->pointers[4];
    format_fullwidth_decimal(record->selected_slot + 1, (u8 *)textBuffer);
    strcat(textBuffer, card_slot_name_label_message);
    slot_titles = card_slot_payload;
    strcat(textBuffer, (char *)slot_titles[record->selected_slot]);
    asset0 = record->text_buffers[0];
    decode_fullwidth_text(asset0, (u8 *)textBuffer, 1);
    assetSlot->display.payload.data = asset0;
    assetSlot->display.block->fields.x = 0xA8;
    assetSlot->display.block->fields.y = 0x110;
    assetSlot = record->pointers[5];
    strcpy(textBuffer, D_800282E8);
    asset1 = record->text_buffers[1];
    decode_fullwidth_text(asset1, (u8 *)textBuffer, 1);
    assetSlot->display.payload.data = asset1;
    assetSlot->display.block->fields.x = 0xA0;
    assetSlot->display.block->fields.y = 0x110;
    recordBase = (CardSaveSlot *)(slot_titles[0] - 0xC);
    if (recordBase[record->selected_slot].halfwords[4] != 0) {
        number_text = &card_slot_detail_number_affixes;
        assetSlot = record->pointers[6];
        strcpy(textBuffer, number_text->prefix);
        format_fullwidth_decimal(recordBase[record->selected_slot].fields.unk_34, (u8 *)numberBuffer);
        strcat(textBuffer, numberBuffer);
        strcat(textBuffer, number_text->suffix);
        asset2 = record->text_buffers[2];
        decode_fullwidth_text(asset2, (u8 *)textBuffer, 1);
        assetSlot->display.payload.data = asset2;
        assetSlot->display.block->fields.x = 0xB8;
        assetSlot->display.block->fields.y = 0x140;
    }
    assetSlot = record->pointers[7];
    format_int_space_padded(recordBase[record->selected_slot].fields.unk_24, 0xA, textBuffer);
    remap_flagged_string_bytes((u8 *)textBuffer);
    asset3 = record->text_buffers[3];
    build_positioned_text_glyphs(asset3, (u8 *)textBuffer, 1);
    assetSlot->display.payload.data = asset3;
    assetSlot->display.block->fields.x = 0x148;
    assetSlot->display.block->fields.y = 0x110;
    recordData = recordBase + record->selected_slot;
    scaledTime = recordData->fields.play_frames / 60;
    elapsedSeconds = scaledTime;
    assetSlot = record->pointers[8];
    hours = elapsedSeconds / 3600;
    value = 0x3E7;
    if (hours < 0x3E8) {
        value = hours;
    }
    format_int_space_padded(value, 3, textBuffer);
    strcat(textBuffer, card_play_time_separator_text);
    totalMinutes = elapsedSeconds / 60;
    format_int_zero_padded(totalMinutes - (hours * 0x3C), 2, numberBuffer);
    strcat(textBuffer, numberBuffer);
    strcat(textBuffer, card_play_time_separator_text);
    format_int_zero_padded(elapsedSeconds - (totalMinutes * 0x3C), 2, numberBuffer);
    strcat(textBuffer, numberBuffer);
    remap_flagged_string_bytes((u8 *)textBuffer);
    asset4 = record->text_buffers[4];
    build_positioned_text_glyphs(asset4, (u8 *)textBuffer, 1);
    assetSlot->display.payload.data = asset4;
    assetSlot->display.block->fields.x = 0x150;
    assetSlot->display.block->fields.y = 0x120;
    displayValue = (u32)recordBase[record->selected_slot].fields.unk_2C;
    assetSlot = record->pointers[9];
    boundedValue = 0x3E7;
    if (displayValue < 0x3E8U) {
        boundedValue = displayValue;
    }
    format_int_space_padded((s32) boundedValue, 3, textBuffer);
    remap_flagged_string_bytes((u8 *)textBuffer);
    asset5 = record->text_buffers[5];
    build_positioned_text_glyphs(asset5, (u8 *)textBuffer, 1);
    assetSlot->display.payload.data = asset5;
    assetSlot->display.block->fields.x = 0x100;
    assetSlot->display.block->fields.y = 0x120;
    assetSlot = record->pointers[10];
    format_int_space_padded(recordBase[record->selected_slot].words[10], 2, textBuffer);
    remap_flagged_string_bytes((u8 *)textBuffer);
    asset6 = record->text_buffers[6];
    build_positioned_text_glyphs(asset6, (u8 *)textBuffer, 1);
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
        assetSlot = record->pointers[11 + value];
        recordData = (CardSaveSlot *)((record->selected_slot * sizeof(*recordData)) + (u32)loop_base);
        if (recordData->fields.icon_flags & (one << value)) {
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
