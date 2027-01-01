/* Card event service */
#include "frontend/card.h"

/* Card event service */

#include "common.h"
#include "sdk/libapi.h"
#include "sdk/memory.h"
#include "frontend/libcard/boot_card_server_state.h"
#include "main.h"

/* Opens and enables memory card events, exiting if any setup step fails. */
void card_boot_open_events(void) {
    int card_done_event;
    int card_error_event;
    int card_timeout_event;
    int card_new_event;
    int hw_done_event;
    int hw_error_event;
    int hw_timeout_event;
    int hw_new_event;

    EnterCriticalSection();
    card_done_event = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL);
    card_sw_done_event[0] = card_done_event;
    if (card_done_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xB9);
        exit(1);
    }
    card_error_event = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, NULL);
    card_sw_error_event[0] = card_error_event;
    if (card_error_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xBB);
        exit(1);
    }
    card_timeout_event = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    card_sw_timeout_event[0] = card_timeout_event;
    if (card_timeout_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xBD);
        exit(1);
    }
    card_new_event = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, NULL);
    card_sw_new_event[0] = card_new_event;
    if (card_new_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xBF);
        exit(1);
    }
    hw_done_event = OpenEvent(HwCARD, EvSpIOE, EvMdINTR, card_boot_latch_hw_done);
    card_hw_done_event[0] = hw_done_event;
    if (hw_done_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xC2);
        exit(1);
    }
    hw_error_event = OpenEvent(HwCARD, EvSpERROR, EvMdINTR, card_boot_latch_hw_error);
    card_hw_error_event[0] = hw_error_event;
    if (hw_error_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xC4);
        exit(1);
    }
    hw_timeout_event = OpenEvent(HwCARD, EvSpTIMOUT, EvMdINTR, card_boot_latch_hw_timeout);
    card_hw_timeout_event[0] = hw_timeout_event;
    if (hw_timeout_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xC6);
        exit(1);
    }
    hw_new_event = OpenEvent(HwCARD, EvSpNEW, EvMdINTR, card_boot_latch_hw_new_card);
    card_hw_new_event[0] = hw_new_event;
    if (hw_new_event == -1) {
        printf(card_event_error_format, card_server_filename, 0xC8);
        exit(1);
    }
    ExitCriticalSection();
    if (EnableEvent(card_sw_done_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xD4);
        exit(1);
    }
    if (EnableEvent(card_sw_error_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xD6);
        exit(1);
    }
    if (EnableEvent(card_sw_timeout_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xD8);
        exit(1);
    }
    if (EnableEvent(card_sw_new_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xDA);
        exit(1);
    }
    if (EnableEvent(card_hw_done_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xDC);
        exit(1);
    }
    if (EnableEvent(card_hw_error_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xDE);
        exit(1);
    }
    if (EnableEvent(card_hw_timeout_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xE0);
        exit(1);
    }
    if (EnableEvent(card_hw_new_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0xE2);
        exit(1);
    }
}

/* The card server clears the full card_save_slot_metadata cache at startup. */
#define CARD_SLOT_CACHE_BYTES 0x280 /* Clear all five 128-byte headers when the card server starts */

/* Clear the slot cache and completion flags on first use. Always open card events and reset the status, presence
 * and operation fields. */
void card_boot_init_server(void) {
    if (card_server_initialized == 0) {
        card_server_initialized = 1;
        card_slot_completion_flags[0] = BOOT_CARD_LOAD_NEEDED;
        card_slot_completion_flags[1] = BOOT_CARD_LOAD_NEEDED;
        bzero(card_save_slot_metadata, CARD_SLOT_CACHE_BYTES);
    }
    card_boot_open_events();
    card_filtered_status[0] = CARD_STATUS_PENDING;
    card_filtered_status[1] = CARD_STATUS_PENDING;
    card_presence_flags.present[0] = CARD_PORT_ABSENT;
    card_presence_flags.present[1] = CARD_PORT_ABSENT;
    card_operation_state[0] = CARD_OPERATION_NONE;
}

/* Closes memory card events, exiting if any close fails. */
void card_boot_close_events(void) {
    EnterCriticalSection();
    if (CloseEvent(card_sw_done_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x107);
        exit(1);
    }
    if (CloseEvent(card_sw_error_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x109);
        exit(1);
    }
    if (CloseEvent(card_sw_timeout_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x10B);
        exit(1);
    }
    if (CloseEvent(card_sw_new_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x10D);
        exit(1);
    }
    if (CloseEvent(card_hw_done_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x10F);
        exit(1);
    }
    if (CloseEvent(card_hw_error_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x111);
        exit(1);
    }
    if (CloseEvent(card_hw_timeout_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x113);
        exit(1);
    }
    if (CloseEvent(card_hw_new_event[0]) == 0) {
        printf(card_event_error_format, card_server_filename, 0x115);
        exit(1);
    }
    ExitCriticalSection();
}
