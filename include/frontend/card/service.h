#ifndef FRONTEND_CARD_SERVICE_H
#define FRONTEND_CARD_SERVICE_H
/* Further prototypes of routines in src/frontend/card/c_server.c. */

#include "common.h"
#include "frontend/card/card_status.h"

struct CardDevSaveWork;

s32 poll_selected_card_slot(void);

s32 count_dev_card_entries_matching_search_path(void);

void card_dev_cache_save_header(s32 entry_index, struct CardDevSaveWork *source);

s32 card_dev_format_card_and_wait(s32 card_index);

s32 card_dev_run_slot_operation(s32 slot_index);

struct CardChooserPresence;
struct CardChooserPresence *card_devkit_debounce_channel_status(void);

s32 card_devkit_dispatch_polled_event(void);

s32 card_devkit_has_directory_name_prefix(s32 count, const u8 *text);

s32 card_devkit_poll_first_software_event(void);

s32 card_devkit_poll_and_debounce_slot_state(void);

s32 card_dev_advance_selected_operation(void);

s32 card_dev_read_save_and_rewrite_header(s32 index, struct CardDevSaveWork *save);

#endif
