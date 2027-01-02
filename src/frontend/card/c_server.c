#include "common.h"
#include "sdk/libapi.h"
#include "sdk/libc.h"
#include "sdk/libetc.h"
#include "frontend/card.h"
#include "frontend/card/checksum_trace_data.h"
#include "frontend/card/decimal_format.h"
#include "frontend/card/event_callbacks.h"
#include "frontend/card/save_image.h"
#include "frontend/card/save_slot.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service.h"
#include "frontend/card/service/event_mode_data.h"
#include "frontend/card/service/operation_state_data.h"
#include "frontend/card/service/selected_channel_data.h"
#include "main/data.h"

/* Opens and enables memory card events, asserting that each operation succeeds. */
void card_dev_open_events(void) {
    s32 event_handle;
    card_server_EnterCriticalSection();
    event_handle = card_server_OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL);
    dev_card_sw_done_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xB4);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, NULL);
    dev_card_sw_error_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xB6);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    dev_card_sw_timeout_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xB8);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, NULL);
    dev_card_sw_new_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xBA);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpIOE, EvMdINTR, card_server_card_dev_event_ioe_handler);
    dev_card_hw_done_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xBD);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpERROR, EvMdINTR, card_server_card_dev_event_error_handler);
    dev_card_hw_error_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xBF);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpTIMOUT, EvMdINTR, card_server_card_dev_event_timeout_handler);
    dev_card_hw_timeout_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xC1);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpNEW, EvMdINTR, card_server_card_dev_event_new_handler);
    dev_card_hw_new_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xC3);
        card_server_exit(1);
    }
    card_server_ExitCriticalSection();
    if (card_server_EnableEvent(dev_card_sw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xCF);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_sw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD1);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_sw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD3);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_sw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD5);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD7);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD9);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xDB);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xDD);
        card_server_exit(1);
    }
}

/* Initializes memory card support when card_first_flg is clear and resets card server state. */
void card_dev_init(void) {
    card_server_printf(card_decimal_format, card_first_flg_label, card_first_flg);
    if (card_first_flg == 0) {
        card_first_flg = 1;
        card_server_InitCARD(1);
        card_server_StartCARD();
        card_server__bu_init();
        card_server_ChangeClearPAD(0);
        dev_card_channel_completion_flags[0] = DEV_CARD_LOAD_NEEDED;
        dev_card_channel_completion_flags[1] = DEV_CARD_LOAD_NEEDED;
        card_server_bzero(card_slot_header_cache, sizeof(card_slot_header_cache));
    }
    card_dev_open_events();
    card_stable_slot_state[0] = CARD_STATUS_PENDING;
    card_stable_slot_state[1] = CARD_STATUS_PENDING;
    card_debounced_channel_flags.present[0] = CARD_PORT_ABSENT;
    card_debounced_channel_flags.present[1] = CARD_PORT_ABSENT;
    card_ui_operation_state = CARD_OPERATION_NONE;
}

/* Closes the eight software and hardware card events and asserts on any failed close. */
void card_dev_close_events(void) {
    card_server_EnterCriticalSection();
    if (card_server_CloseEvent(dev_card_sw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xFD);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_sw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xFF);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_sw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x101);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_sw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x103);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x105);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x107);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x109);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x10B);
        card_server_exit(1);
    }
    card_server_ExitCriticalSection();
}

/* Returns the current card UI operation state. */
s32 card_dev_get_op_state(void) {
    return card_ui_operation_state;
}

/*
 * Advances the card request: info returns CARD_STATUS_READY for a channel loaded before, else starts a load once a
 * port is ready; a load ends with CARD_STATUS_CHANGED; an unknown request returns CARD_STATUS_FAILED.
 */
s32 poll_selected_card_slot(void) {
    s32 status;
    s32 *slot_flag;
    s32 *completion_flag;
    s32 selected_channel;
    u32 operation;

    operation = card_ui_operation_state;
    status = CARD_STATUS_PENDING;
    if (operation != CARD_OPERATION_NONE) {
        switch (operation) {
        case CARD_OPERATION_INFO:
            slot_flag = &dev_card_channel_completion_flags[0];
            if (card_selected_channel != DEV_CARD_PORT_ONE) {
                slot_flag = &dev_card_channel_completion_flags[1];
            }
            if (*slot_flag != DEV_CARD_LOAD_NEEDED) {
                card_ui_operation_state = CARD_OPERATION_NONE;
                status = CARD_STATUS_READY;
            } else if (((card_server__card_status(0) & 1) != 0) ||
                       ((card_server__card_status(1) & 1) != 0)) {
                card_dev_drain_software_events();
                while (card_server__card_load(card_selected_channel) == 0) {
                }
                card_ui_event_mode = CARD_EVENTS_SOFTWARE;
                card_ui_operation_state = CARD_OPERATION_LOAD;
            }
            return status;
        case CARD_OPERATION_CLEAR:
            break;
        case CARD_OPERATION_LOAD:
            selected_channel = card_selected_channel;
            completion_flag = dev_card_channel_completion_flags;
            if (selected_channel != DEV_CARD_PORT_ONE) {
                completion_flag++;
            }
            status = CARD_STATUS_CHANGED;
            *completion_flag = DEV_CARD_LOAD_DONE;
            card_ui_operation_state = CARD_OPERATION_NONE;
            break;
        default:
            status = CARD_STATUS_FAILED;
            break;
        }
    }
    return status;
}

/* Card clear step: start loading the selected card; if the load is refused, end the request with CARD_STATUS_FAILED,
 * else move on and return CARD_STATUS_PENDING. */
s32 card_dev_start_load_after_clear(void) {
    s32 result;

    result = CARD_STATUS_PENDING;

    if (card_ui_operation_state == CARD_OPERATION_CLEAR) {
        card_dev_drain_software_events();
        if (card_server__card_load(card_selected_channel) == 0) {
            card_ui_operation_state = CARD_OPERATION_NONE;
            result = CARD_STATUS_FAILED;
        } else {
            card_ui_event_mode = CARD_EVENTS_SOFTWARE;
            card_ui_operation_state++;
        }
    }
    return result;
}

/* Advances the selected operation of the card screen by one step. INFO starts to clear the new-card mark or reports
 * a failure; LOAD clears the completion flag of the selected channel and reports an unformatted card. */
s32 card_dev_advance_selected_operation(void) {
    s32 operation;
    s32 status;
    s32 *completion_flag;

    operation = card_ui_operation_state;
    status = CARD_STATUS_PENDING;
    if (operation != CARD_OPERATION_NONE) {
        switch (operation) {
        case CARD_OPERATION_INFO:
            card_dev_drain_hardware_events();
            if ((card_server__card_clear(card_selected_channel) != 0) &&
                ((card_server__card_status(card_selected_channel != DEV_CARD_PORT_ONE) & 4) != 0)) {
                card_ui_event_mode = operation;
                card_ui_operation_state++;
                break;
            }
            card_ui_operation_state = CARD_OPERATION_NONE;
            status = CARD_STATUS_FAILED;
            break;
        case CARD_OPERATION_LOAD:
            completion_flag = dev_card_channel_completion_flags;
            if (card_selected_channel != DEV_CARD_PORT_ONE) {
                completion_flag++;
            }
            status = CARD_STATUS_UNFORMATTED;
            *completion_flag = DEV_CARD_LOAD_NEEDED;
            card_ui_operation_state = CARD_OPERATION_NONE;
            break;
        default:
            status = CARD_STATUS_FAILED;
            break;
        }
    }
    return status;
}

/* Ends any running card request and returns CARD_STATUS_NO_CARD if one was running, else CARD_STATUS_PENDING. */
s32 card_dev_clear_op_no_card(void) {
    s32 status;

    status = CARD_STATUS_PENDING;
    if (card_ui_operation_state != CARD_OPERATION_NONE) {
        status = CARD_STATUS_NO_CARD;
        card_ui_operation_state = CARD_OPERATION_NONE;
    }
    return status;
}

/* End the current card request and return 5 if one was active, otherwise 0. */
s32 card_dev_clear_op_failed(void) {
    s32 result;

    result = CARD_STATUS_PENDING;
    if (card_ui_operation_state != CARD_OPERATION_NONE) {
        result = CARD_STATUS_FAILED;
        card_ui_operation_state = CARD_OPERATION_NONE;
    }
    return result;
}

/* Request information on a card, retrying until the request is accepted, then record CARD_OPERATION_INFO with
 * software events. Always returns 1. */
s32 card_dev_start_info_request(s32 channel) {
    card_dev_drain_software_events();
    do {

    } while (card_server__card_info(channel) == 0);
    card_ui_event_mode = CARD_EVENTS_SOFTWARE;
    card_ui_operation_state = CARD_OPERATION_INFO;
    return 1;
}

/* Returns which of the software events of a card has come, enum CardEvent. */
s32 card_devkit_poll_first_software_event(void) {
    s32 result;

    result = CARD_EVENT_NONE;
    if (card_server_TestEvent(dev_card_sw_done_event) != 0) {
        result = CARD_EVENT_DONE;
    } else {
        if (card_server_TestEvent(dev_card_sw_error_event) != 0) {
            result = CARD_EVENT_ERROR;
        } else {
            if (card_server_TestEvent(dev_card_sw_timeout_event) != 0) {
                result = CARD_EVENT_TIMEOUT;
            } else {
                if (card_server_TestEvent(dev_card_sw_new_event) != 0) {
                    result = CARD_EVENT_NEW;
                }
            }
        }
    }
    return result;
}

/* Clears any pending card software events (done, error, timeout and new card) by testing each one. */
void card_dev_drain_software_events(void) {
    card_server_TestEvent(dev_card_sw_done_event);
    card_server_TestEvent(dev_card_sw_error_event);
    card_server_TestEvent(dev_card_sw_timeout_event);
    card_server_TestEvent(dev_card_sw_new_event);
}

/* Return the hardware status. If nonzero, clear it and test the four hardware events before returning. */
s32 card_server_card_boot_take_hardware_status(void) {
    s32 hardware_event;

    hardware_event = CARD_EVENT_NONE;
    if (card_dev_hardware_status != CARD_EVENT_NONE) {
        hardware_event = card_dev_hardware_status;
        card_dev_drain_hardware_events();
    }
    return hardware_event;
}

/* Clears the card hardware status and any pending hardware events (done, error, timeout and new card). */
void card_dev_drain_hardware_events(void) {
    card_dev_hardware_status = CARD_EVENT_NONE;
    card_server_TestEvent(dev_card_hw_done_event);
    card_server_TestEvent(dev_card_hw_error_event);
    card_server_TestEvent(dev_card_hw_timeout_event);
    card_server_TestEvent(dev_card_hw_new_event);
}

typedef card_dev_event_callback_fn Callback;
typedef card_dev_event_table CallbackTable;

typedef struct CallbackTables {
    CallbackTable software;
    Callback pad;
    CallbackTable hardware;
} CallbackTables;

/* Polls the event set of the running card request and, when an event arrived, runs its callback and returns the
 * result; else returns 0. */
s32 card_devkit_dispatch_polled_event(void) {
    CallbackTables callbacks;
    CallbackTables *tables;
    Callback callback;
    s32 mode;
    s32 result;

    callbacks.software = card_devkit_software_event_callbacks;
    callbacks.hardware = card_devkit_hardware_event_callbacks;
    result = CARD_STATUS_PENDING;
    mode = card_ui_event_mode;
    tables = &callbacks;
    if (mode == CARD_EVENTS_SOFTWARE) {
        result = card_devkit_poll_first_software_event();
        if (result != CARD_EVENT_NONE) {
            callback = tables->software.handlers[result];
            result = callback();
        }
    } else if (mode == CARD_EVENTS_HARDWARE) {
        result = card_server_card_boot_take_hardware_status();
        if (result != CARD_EVENT_NONE) {
            callback = tables->hardware.handlers[result];
            result = callback();
        }
    }
    return result;
}

/* Returns the card's current poll result; separately settles the channel's stable state, after repeats for
 * unformatted, failed or no card. */
s32 card_devkit_poll_and_debounce_slot_state(void) {
    s32 state;
    s32 slot_index;

    state = card_devkit_dispatch_polled_event();
    slot_index = card_dev_get_selected_channel_index();
    if (state != CARD_STATUS_PENDING) {
        if (card_last_polled_slot_state[slot_index] == state) {
            card_slot_state_repeat_count[slot_index]++;
        } else {
            card_slot_state_repeat_count[slot_index] = 0;
        }
        card_last_polled_slot_state[slot_index] = state;
        switch (state) {
        case CARD_STATUS_READY:
        case CARD_STATUS_CHANGED:
            card_stable_slot_state[slot_index] = state;
            break;
        case CARD_STATUS_UNFORMATTED:
            if (card_slot_state_repeat_count[slot_index] >= 4) {
                card_stable_slot_state[slot_index] = state;
            }
            break;
        case CARD_STATUS_FAILED:
        case CARD_STATUS_NO_CARD:
            if (card_slot_state_repeat_count[slot_index] >= 11) {
                card_stable_slot_state[slot_index] = state;
            }
            break;
        default:
            break;
        }
        set_card_selection_state(slot_index);
    }
    return state;
}

/* Updates a slot's flag after four repeats of a nonzero state and returns the flag array. */
CardChooserPresence *card_devkit_debounce_channel_status(void) {
    s32 event;
    s32 slot_index;

    event = card_devkit_poll_first_software_event();
    if (event != CARD_EVENT_NONE) {
        slot_index = card_dev_get_selected_channel_index();
        if (card_last_polled_channel_event[slot_index] == event) {
            card_channel_state_repeat_count[slot_index]++;
        } else {
            card_channel_state_repeat_count[slot_index] = 0;
        }
        card_last_polled_channel_event[slot_index] = event;
        if ((event == CARD_EVENT_DONE) || (event == CARD_EVENT_NEW)) {
            if (card_channel_state_repeat_count[slot_index] >= 4) {
                card_debounced_channel_flags.present[slot_index] = CARD_PORT_PRESENT;
            }
        } else if (card_channel_state_repeat_count[slot_index] >= 4) {
            card_debounced_channel_flags.present[slot_index] = CARD_PORT_ABSENT;
        }
        toggle_card_selection_state();
    }
    return &card_debounced_channel_flags;
}

/* Print stored card state and both channel status values. */
void card_dev_print_status(void) {
    card_server_card_diagnostic_printf(dev_card_channel_format, card_selected_channel);
    card_server_card_diagnostic_printf(dev_card_operation_state_format, card_ui_operation_state);
    card_server_card_diagnostic_printf(dev_card_event_mode_format, card_ui_event_mode);
    card_server_card_diagnostic_printf(dev_card_hardware_status_format, card_dev_hardware_status);
    card_server_card_diagnostic_printf(dev_card_channel_zero_status_format, card_server__card_status(0));
    card_server_card_diagnostic_printf(dev_card_channel_one_status_format, card_server__card_status(1));
}

/* Returns whether the selected channel is nonzero. */
s32 card_dev_get_selected_channel_index(void) {
    return card_selected_channel != DEV_CARD_PORT_ONE;
}

/* Collects entries matching the selected search path and returns their count. */
s32 count_dev_card_entries_matching_search_path(void) {
    char search_path[32];
    const char **path_prefix;
    MainCardDirectoryEntry *entry;
    s32 entry_count;

    entry_count = 0;
    entry = dev_card_directory;
    path_prefix = &dev_card_paths[0];
    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        path_prefix = &dev_card_paths[0] + 1;
    }
    card_server_strcpy(search_path, *path_prefix);
    card_server_strcat(search_path, dev_card_directory_wildcard);
    if (card_server_firstfile2(search_path, entry) != 0) {
        do {
            entry_count += 1;
            entry++;
        } while (card_server_nextfile(entry) == entry);
    }
    return entry_count;
}

/* Return 15 minus the entry sum divided by 8192, rounding the quotient toward zero. */
s32 card_dev_calc_remaining_8k_blocks(s32 entry_count) {
    s32 unused_stack[2];
    s32 i;   /* a2 */
    s32 sum; /* v1 */
    MainCardDirectoryEntry *entry; /* a1 */
    s32 total_bytes;   /* v0 */
    i = 0;
    sum = 0;
    if (entry_count > 0) {
        entry = dev_card_directory;
        do {
            sum += (entry++)->size;
            i += 1;
        } while (i < entry_count);
    }
    total_bytes = sum;
    sum = (total_bytes / 8192);
    return 0xF - sum;
}

/* Returns whether text matches a record prefix, comparing at most 21 bytes. */
s32 card_devkit_has_directory_name_prefix(s32 count, const u8 *text) {
    s32 record_index;
    s32 matched;
    s32 mismatch;
    s32 i;

    matched = 0;
    for (record_index = 0; record_index < count; record_index++) {
        mismatch = 0;
        for (i = 0; i < 21; i++) {
            if (text[i] == 0) {
                break;
            }
            if (text[i] != dev_card_directory[record_index].name[i]) {
                mismatch++;
                break;
            }
        }
        if (mismatch == 0) {
            matched = 1;
            break;
        }
    }
    return matched;
}

/* Formats the card in the given slot and waits. Returns CARD_EVENT_DONE, CARD_STATUS_NO_CARD on a timeout, else
 * CARD_STATUS_FAILED. */
s32 card_dev_format_card_and_wait(s32 card_index) {
    const char **card_path;
    s32 wait_frames;
    s32 status;

    wait_frames = 0;
    card_server__card_wait(0);
    card_server__card_wait(1);
    card_dev_drain_hardware_events();
    card_path = dev_card_paths;
    if (card_index != 0) {
        card_path++;
    }
    card_server_format(*card_path);
    while (1) {
        status = card_server_card_boot_take_hardware_status();
        if (status != CARD_EVENT_NONE) {
            break;
        }
        wait_frames++;
        card_server_VSync(VSYNC_WAIT_NEXT);
    }
    card_server_printf(card_decimal_format, card_counter_label, wait_frames);
    if (status != CARD_EVENT_DONE) {
        if (status == CARD_EVENT_TIMEOUT) {
            status = CARD_STATUS_NO_CARD;
        } else {
            status = CARD_STATUS_FAILED;
        }
    }
    return status;
}

/* Builds the path of a card file from the selected channel's base path, the save file prefix and the name of the
 * given slot. */
void card_dev_build_slot_path(char *path, s32 entry_index) {
    const char **card_path;

    card_path = &dev_card_paths[0];
    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        card_path = &dev_card_paths[0] + 1;
    }
    card_server_strcpy(path, *card_path);
    card_server_strcat(path, dev_card_save_file_prefix);
    card_server_strcat(path, dev_card_slot_names[entry_index]);
}

/* Reads a file range in 128-byte units and returns whether the full read succeeded. */
s32 card_dev_read_file_units_128(const char *file_path, void *buffer, s32 unit_count, s32 unit_offset) {
    s32 fd;
    s32 success;
    s32 byte_count;
    s32 error;

    success = 0;
    fd = card_server_open(file_path, 1);
    error = -1;
    if (fd != error) {
        byte_count = unit_count << 7;
        if (unit_offset == 0 || card_server_lseek(fd, unit_offset << 7, 0) != error) {
            if (card_server_read(fd, buffer, byte_count) == byte_count) {
                success = 1;
            }
        }
        card_server_close(fd);
    }
    return success;
}

/* Writes 128-byte blocks to a file, optionally creating it first. */
s32 card_dev_write_file_units_128(const char *filename, void *buffer, s32 unit_count, s32 unit_offset,
                                  s32 skip_create) {
    s32 success;
    s32 fd;
    s32 byte_count;

    success = 0;
    switch (skip_create) {
    case CARD_CREATE_BEFORE_WRITE:
        fd = card_server_open(filename, 0x30200);
        if (fd == -1) {
            break;
        }
        card_server_close(fd);
    /* fallthrough */
    default:
        fd = card_server_open(filename, 2);
        if (fd != -1) {
            if ((unit_offset == 0) || (card_server_lseek(fd, unit_offset << 7, 0) != -1)) {
                byte_count = unit_count << 7;
                if (card_server_write(fd, buffer, byte_count) == byte_count) {
                    success = 1;
                }
            }
            card_server_close(fd);
        }
    }
    return success;
}

/* Returns the first signed word of the indexed 128-byte record. */
s32 card_dev_get_slot_marker(s32 record_index) {
    return card_slot_header_cache[record_index].marker;
}

/* Notes whether the slot's save file is on the card and, if so, reads its header into the cache. Returns 0 only if
 * that read fails. */
s32 card_dev_load_slot_metadata(s32 slot_index) {
    char slot_path[32];
    s32 *directory_count;
    s32 lookup_result;
    s32 result;

    result = 1;
    card_dev_build_slot_path(slot_path, slot_index);
    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        directory_count = dev_card_directory_counts + 1;
    } else {
        directory_count = dev_card_directory_counts;
    }
    lookup_result = card_devkit_has_directory_name_prefix(*directory_count, &slot_path[5]);
    card_slot_header_cache[slot_index].marker = lookup_result;
    if (lookup_result != 0) {
        result = card_dev_read_file_units_128(slot_path, &card_slot_header_cache[slot_index], 1, CARD_SLOT_HEADER_UNIT);
        card_slot_header_cache[slot_index].marker = 1;
    }
    return result;
}

/* Copy the save's header into the slot header cache and mark the slot occupied. */
void card_dev_cache_save_header(s32 entry_index, struct CardDevSaveWork *source) {
    const u8 *header = source->slot_header;

    memcpy(&card_slot_header_cache[entry_index], header, sizeof(*card_slot_header_cache));
    card_slot_header_cache[entry_index].marker = 1;
}

/* Compute, store, and print the XOR checksum of the game-save work data. */
void card_dev_store_save_xor_checksum(CardDevSaveWork *save) {
    s32 *save_word;
    s32 word;
    s32 check_sum;
    s32 words_left;

    check_sum = 0;
    save_word = &save->dungeon_save_marker;
    words_left = 0x1781;
    do {
        word = *save_word;
        save_word += 1;
        words_left -= 1;
        check_sum ^= word;
    } while (words_left >= 0);
    save->checksum = check_sum;
    card_server_printf(checksum_trace_format, saved_checksum_label, check_sum);
}

/* Computes the game-save XOR checksum and compares it with the stored checksum. */
s32 card_dev_verify_save_xor_checksum(CardDevSaveWork *save) {
    u32 *word;
    u32 checksum;
    s32 count;

    checksum = 0;
    word = &save->dungeon_save_marker;
    if (save != NULL) {
        count = checksum;
    } else {
        count = checksum;
    }
    do {
        checksum ^= *word;
        word++;
        count++;
    } while (count < 0x1782);

    card_server_printf(checksum_trace_format, computed_checksum_label, checksum);
    card_server_printf(checksum_trace_format, saved_checksum_label,
                       save->checksum);
    return save->checksum == checksum;
}

/* Saves to a slot by way of the file of slot 5: an existing save is renamed to it, the new data is written there, and
 * it is renamed back. */
s32 card_dev_write_save_via_temporary_path(s32 entry_id, struct CardDevSaveWork *save) {
    u8 slot_path[32];
    u8 temporary_path[32];
    s32 result;

    card_dev_build_slot_path(slot_path, entry_id);
    card_dev_build_slot_path(temporary_path, CARD_TEMPORARY_SUFFIX);
    if (card_slot_header_cache[entry_id].marker != 0) {
        card_server_rename(slot_path, temporary_path);
    }
    card_dev_store_save_xor_checksum(save);
    result = card_dev_write_file_units_128(temporary_path, save, CARD_SAVE_FILE_UNITS, 0,
                                           card_slot_header_cache[entry_id].marker);
    if (result != 0) {
        card_dev_cache_save_header(entry_id, save);
    }
    card_server_rename(temporary_path, slot_path);
    return result;
}

/* Reads a selected card file and, after a successful data check, writes its cached slot header. */
s32 card_dev_read_save_and_rewrite_header(s32 index, CardDevSaveWork *save) {
    u8 slot_path[32];
    s32 result;

    card_dev_build_slot_path(slot_path, index);
    result = card_dev_read_file_units_128(slot_path, save, CARD_SAVE_FILE_UNITS, 0);
    if (result != 0) {
        result = card_dev_verify_save_xor_checksum(save);
        if (result != 0) {
            result = card_dev_write_file_units_128(slot_path, &card_slot_header_cache[index], 1, CARD_SLOT_HEADER_UNIT,
                                                   card_slot_header_cache[index].marker);
        } else {
            card_server_puts(dev_card_invalid_data_message);
        }
    }
    return result;
}

/* Cache the selected card channel's directory file count and its remaining 8 KiB blocks. */
void card_dev_cache_slot_summary(void) {
    s32 channel;
    s32 entry_count;

    channel = card_selected_channel != DEV_CARD_PORT_ONE;
    entry_count = count_dev_card_entries_matching_search_path();
    dev_card_directory_counts[channel] = entry_count;
    dev_card_remaining_8k_blocks[channel] = card_dev_calc_remaining_8k_blocks(entry_count);
}

/* Return the cached number of free 8 KiB blocks for the selected card. */
s32 card_dev_get_remaining_block_summary(void) {
    s32 *entry = dev_card_remaining_8k_blocks;

    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        entry++;
    }
    return *entry;
}

/* Return how many of the five cached card slot headers are marked occupied. */
s32 card_dev_count_cached_slots(void) {
    s32 count;
    s32 index;
    s32 marker;

    count = 0;
    index = 0;
    do {
        marker = card_slot_header_cache[index].marker;
        index++;
        if (marker != 0) {
            count++;
        }
    } while (index < CARD_SLOT_COUNT);

    return count;
}

/* Delete a slot's save file and wait for the card; for slots below 5 it also clears the cached marker and adds 3 free
 * blocks. Return 1 on success. */
s32 card_dev_run_slot_operation(s32 slot_index) {
    char path[32];
    s32 wait_frames;
    s32 erase_status;

    wait_frames = 0;
    card_dev_build_slot_path(path, slot_index);
    card_server__card_wait(0);
    card_server__card_wait(1);
    card_dev_drain_hardware_events();
    card_server_erase(path);
    do {
        erase_status = card_server_card_boot_take_hardware_status();
        if (erase_status == CARD_EVENT_NONE) {
            wait_frames++;
            card_server_VSync(VSYNC_WAIT_NEXT);
        }
    } while (erase_status == CARD_EVENT_NONE);
    card_server_printf(card_decimal_format, card_counter_label, wait_frames);

    if (slot_index < CARD_SLOT_COUNT) {
        s32 channel = card_selected_channel;

        card_slot_header_cache[slot_index].marker = 0;
        dev_card_remaining_8k_blocks[channel != DEV_CARD_PORT_ONE] += CARD_SAVE_BLOCKS;
    }
    return erase_status == CARD_EVENT_DONE;
}
