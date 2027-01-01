#include "frontend/card/save_image.h"
/* Save file updates. */
#include "frontend/libcard/save_file_load_and_write.h"
#include "frontend/card.h"

#define CARD_SLOT_PATH_BYTES 32

/* Checks the stored checksum against the XOR of 6014 data words. */
s32 card_boot_verify_save_xor_checksum(CardSaveImage *save) {
    s32 *data_word;
    s32 checksum;
    s32 word_index;
    s32 more_words;

    checksum = 0;
    data_word = save->data.words;
    word_index = 0;
    do {
        checksum ^= *data_word++;
        word_index++;
        more_words = word_index < 6014;
    } while (more_words);
    return save->checksum == checksum;
}

/* Updates slot data using a temporary filename before restoring the slot filename. */
s32 card_boot_write_save_via_temporary_path(s32 slot, CardSaveImage *save) {
    char slot_name[CARD_SLOT_PATH_BYTES];
    char temporary_name[CARD_SLOT_PATH_BYTES];
    CardSaveSlot *slot_table;
    CardSaveSlot *slot_entry;
    s32 result;

    card_boot_build_slot_path(slot_name, slot);
    card_boot_build_slot_path(temporary_name, CARD_TEMPORARY_SUFFIX);
    slot_table = card_save_slot_metadata;
    slot_entry = &slot_table[slot];
    if (slot_entry->marker != 0) {
        rename(slot_name, temporary_name);
    }
    save->checksum = 0;
    card_boot_store_save_xor_checksum(save);
    result = card_boot_write_file_units_128(temporary_name, save, CARD_SAVE_FILE_UNITS, 0, slot_entry->marker);
    if (result != 0) {
        card_boot_cache_save_header(slot, save);
        card_boot_refresh_directory_summary();
    }
    rename(temporary_name, slot_name);
    return result;
}

/* On load, clear the dungeon save marker on the card and restore it in RAM.
 * For a copy, clear it only in the image. Return 0 on read, checksum or final write failure. */
s32 card_boot_load_save_and_clear_marker(s32 entry_index, CardSaveImage *save, s32 update_entry) {
    char slot_path[CARD_SLOT_PATH_BYTES];
    CardSaveSlot *entry_table;
    CardSaveSlot *entry;
    s32 saved_dungeon_marker;
    s32 success;

    card_boot_build_slot_path(slot_path, entry_index);
    success = card_boot_read_file_units_128(slot_path, save, CARD_SAVE_FILE_UNITS, 0);
    if (success != 0) {
        success = card_boot_verify_save_xor_checksum(save);
        if (success != 0) {
            if (update_entry != 0) {
                saved_dungeon_marker = save->data.fields.dungeon_save_marker;
                save->data.fields.dungeon_save_marker = 0;
                save->checksum = 0;
                card_boot_store_save_xor_checksum(save);
                entry_table = card_save_slot_metadata;
                entry = &entry_table[entry_index];
                entry->saved_mode.parts.dungeon_save_marker = 0;
                entry->checksum = save->checksum;
                card_boot_write_file_units_128(slot_path, entry, 1, CARD_SLOT_HEADER_UNIT, entry->marker);
                success = card_boot_write_file_units_128(slot_path, save, 1, 0, entry->marker);
                save->data.fields.dungeon_save_marker = saved_dungeon_marker;
            } else {
                save->data.fields.dungeon_save_marker = 0;
            }
        }
    }
    return success;
}
