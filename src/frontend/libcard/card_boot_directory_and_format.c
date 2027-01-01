/* Card directory operations. */
#include "frontend/libcard/card_boot_directory_and_format.h"
#include "frontend/card.h"
#include "main/data.h"

/* Collect directory entries matching the selected search path and return their count. */
s32 count_entries_matching_search_path(void) {
    char search_path[32];
    MainCardDirectoryEntry *dir_entry;
    const char *const *path_ptr;
    s32 file_count;

    file_count = 0;
    dir_entry = boot_card_directory;
    path_ptr = boot_card_paths;
    if (card_selected_channel_alias[0] != BOOT_CARD_PORT_ONE) {
        path_ptr++;
    }

    strcpy(search_path, *path_ptr);
    strcat(search_path, card_directory_search_wildcard);

    if (firstfile2(search_path, boot_card_directory) != 0) {
        do {
            file_count++;
            dir_entry++;
        } while (nextfile(dir_entry) == dir_entry);
    }

    return file_count;
}

/* Sum the file sizes in bytes and subtract the number of whole 8192-byte blocks from 15. */
s32 card_boot_calc_remaining_8k_blocks(s32 entry_count) {
    const MainCardDirectoryEntry *entry;
    s32 total_size;
    s32 entry_index;
    s32 size_value;
    const MainCardDirectoryEntry *base;

    entry_index = 0;
    total_size = entry_index;
    base = boot_card_directory;
    if (entry_count > 0) {
        entry = base;
        do {
            size_value = entry->size;
            total_size += size_value;
            entry += 1;
            entry_index += 1;
        } while (entry_index < entry_count);
    }
    size_value = total_size;
    total_size = (size_value / 8192);
    return 0xF - total_size;
}

/* Return whether any of the first count records begins with text; at most 21 bytes are compared. */
s32 card_boot_has_directory_name_prefix(s32 count, const char *text) {
    s32 record_index;
    s32 found;
    const MainCardDirectoryEntry *records;

    record_index = 0;
    found = record_index;
    records = boot_card_directory;
    if (count > 0) {
        const MainCardDirectoryEntry *record;

        record = records;
        do {
            s32 mismatch;
            s32 char_index;

            mismatch = 0;
            char_index = mismatch;
            do {
                u8 character;

                character = text[char_index];
                if (character == 0) {
                    break;
                }
                if (character != record->name[char_index]) {
                    mismatch++;
                    break;
                }
                char_index++;
            } while (char_index < 0x15);
            if (mismatch == 0) {
                found = 1;
                break;
            }
            record_index++;
            record++;
        } while (record_index < count);
    }
    return found;
}

/* Format the selected memory card and return its completion status. */
s32 card_boot_format_card_and_wait(s32 card_slot) {
    const char *const *card_device;
    s32 status;

    _card_wait(0);
    _card_wait(1);
    card_boot_drain_hardware_events();
    card_device = &boot_card_paths[0];
    if (card_slot != 0) {
        card_device = &boot_card_paths[1];
    }
    format(*card_device);
    do {
        status = card_boot_take_hardware_status();
        if (status == CARD_EVENT_NONE) {
            VSync(VSYNC_WAIT_NEXT);
        }
    } while (status == CARD_EVENT_NONE);
    if (status != CARD_EVENT_DONE) {
        if (status == CARD_EVENT_TIMEOUT) {
            status = CARD_STATUS_NO_CARD;
        } else {
            status = CARD_STATUS_FAILED;
        }
    }
    return status;
}

/* Builds the path of a save slot's file from the selected card's path, the file name prefix and the slot's name. */
void card_boot_build_slot_path(char *dest, s32 suffix_index) {
    const char *const *prefix_ptr;

    prefix_ptr = boot_card_paths;
    if (card_selected_channel_alias[0] != BOOT_CARD_PORT_ONE) {
        prefix_ptr++;
    }
    strcpy(dest, *prefix_ptr);
    strcat(dest, card_slot_file_name_prefix);
    strcat(dest, boot_card_slot_names[suffix_index]);
}
