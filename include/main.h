#ifndef MAIN_H
#define MAIN_H
/* The release's memory card routines: channel, events, card status, save files and slot headers. */

#include "common.h"
#include "frontend/card/card_status.h"

struct CardChooserPresence;
struct CardSaveImage;

/* card_boot_select_channel_mode.c */
void card_boot_select_channel_mode(s32 selected_channel);

/* card_boot_toggle_channel.c */
void card_boot_toggle_channel(void);

/* card_boot_reset_operation_and_drain_events.c */
void card_boot_reset_operation_and_drain_events(void);

/* card_boot_latch_hw_done.c */
s32 card_boot_latch_hw_done(void);

/* card_boot_latch_hw_error.c */
s32 card_boot_latch_hw_error(void);

/* card_boot_latch_hw_timeout.c */
s32 card_boot_latch_hw_timeout(void);

/* card_boot_latch_hw_new_card.c */
s32 card_boot_latch_hw_new_card(void);

/* card_boot_get_operation_state.c */
s32 card_boot_get_operation_state(void);

/* card_advance_selected_operation.c */
s32 card_advance_selected_operation(void);

/* card_boot_start_load_after_clear.c */
s32 card_boot_start_load_after_clear(void);

/* card_poll_selected_operation_state.c */
s32 card_poll_selected_operation_state(void);

/* card_boot_timeout_operation.c */
s32 card_boot_timeout_operation(void);

/* card_boot_fail_operation.c */
s32 card_boot_fail_operation(void);

/* card_boot_request_info.c */
s32 card_boot_request_info(s32 card_channel);

/* card_boot_poll_software_events.c */
s32 card_boot_poll_software_events(void);

/* card_boot_drain_software_events.c */
void card_boot_drain_software_events(void);

/* card_boot_take_hardware_status.c */
s32 card_boot_take_hardware_status(void);

/* card_boot_drain_hardware_events.c */
void card_boot_drain_hardware_events(void);

/* card_boot_dispatch_event_callbacks.c */
s32 card_boot_dispatch_event_callbacks(void);

/* card_boot_debounce_card_status_events.c */
s32 card_boot_debounce_card_status_events(void);

/* card_boot_debounce_card_presence.c */
struct CardChooserPresence *card_boot_debounce_card_presence(void);

/* no_op_card_stub.c */
void noop_card_input_hook(void);

/* card_boot_get_selected_channel_index.c */
s32 card_boot_get_selected_channel_index(void);

/* card_boot_read_file_units_128.c */
s32 card_boot_read_file_units_128(char *path, void *buffer, s32 unit_count, s32 unit_offset);

/* card_boot_write_file_units_128.c */
s32 card_boot_write_file_units_128(char *path, void *buffer, s32 unit_count, s32 unit_offset, s32 skip_create);

/* card_boot_get_slot_marker.c */
s32 card_boot_get_slot_marker(s32 entry_index);

/* card_boot_load_slot_metadata.c */
s32 card_boot_load_slot_metadata(s32 slot);

/* card_boot_cache_save_header.c */
void card_boot_cache_save_header(s32 entry_index, struct CardSaveImage *source);

/* card_boot_store_save_xor_checksum.c */
void card_boot_store_save_xor_checksum(struct CardSaveImage *save);

/* card_boot_refresh_directory_summary.c */
void card_boot_refresh_directory_summary(void);

/* card_boot_get_remaining_block_summary.c */
s32 card_boot_get_remaining_block_summary(void);

#include "frontend/libcard/save_slot_files.h"

#endif
