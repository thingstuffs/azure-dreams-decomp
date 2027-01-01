#ifndef FRONTEND_LIBCARD_BOOT_CARD_SERVER_STATE_H
#define FRONTEND_LIBCARD_BOOT_CARD_SERVER_STATE_H
#include "common.h"
#include "sdk/libc.h"

struct CardSaveImage;

/* Runtime/storage views. This diagnostic header makes no allocation claim. */
#include "frontend/libcard/event_callbacks.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/card.h"
extern const char card_event_error_format[];
extern const char card_server_filename[];
extern CallbackSet card_software_handlers;
extern CallbackSet card_hardware_handlers;
extern const char *const boot_card_paths[];
extern const char *const boot_card_slot_names[];
extern s32 card_status_repeats[];
extern s32 card_last_status[];
extern s32 card_presence_repeats[];
extern s32 card_last_presence_event[];
extern s32 card_sw_done_event[];
extern s32 card_sw_error_event[];
extern s32 card_sw_timeout_event[];
extern s32 card_sw_new_event[];
extern s32 card_hw_done_event[];
extern s32 card_hw_error_event[];
extern s32 card_hw_timeout_event[];
extern s32 card_hw_new_event[];
extern MainCardDirectoryEntry boot_card_directory[15];
extern s32 card_operation_state[2];
enum BootCardChannel {
    BOOT_CARD_PORT_ONE = 0,
    BOOT_CARD_PORT_TWO = 16
};
extern s32 card_selected_channel_alias[];
extern s32 card_filtered_status[2];
extern CardChooserPresence card_presence_flags;
extern s32 card_event_backend_mode[];
extern s32 card_hardware_status[];

enum BootCardLoadCache {
    BOOT_CARD_LOAD_NEEDED = 0,
    BOOT_CARD_LOAD_DONE = 1
};
extern s32 card_slot_completion_flags[2];
extern s32 card_remaining_block_counts[];
extern s32 card_directory_counts[];

extern void _card_wait(s32 channel);
extern void exit(s32 status) __attribute__((noreturn));
#include "sdk/libapi.h"

/* The next two headers declare the MAIN card operations and the frontend helpers for counting saves and deleting
 * files. */
#include "main.h"
#include "frontend/libcard/save_slot_files.h"
#endif
