#ifndef FRONTEND_CARD_SERVICE_H
#define FRONTEND_CARD_SERVICE_H
/* Prototypes of the functions defined in src/frontend/card/service/. */

#include "common.h"
#include "frontend/card/card_status.h"

struct CardDevSaveWork;

/* poll_selected_card_slot.c */
s32 poll_selected_card_slot(void);

/* count_dev_card_entries_matching_search_path.c */
s32 count_dev_card_entries_matching_search_path(void);

/* card_dev_cache_save_header.c */
void card_dev_cache_save_header(s32 entry_index, struct CardDevSaveWork *source);

/* card_dev_format_card_and_wait.c */
s32 card_dev_format_card_and_wait(s32 card_index);

/* card_dev_run_slot_operation.c */
s32 card_dev_run_slot_operation(s32 slot_index);

/* card_devkit_debounce_channel_status.c */
struct CardChooserPresence;
struct CardChooserPresence *card_devkit_debounce_channel_status(void);

/* card_devkit_dispatch_polled_event.c */
s32 card_devkit_dispatch_polled_event(void);

/* card_devkit_has_directory_name_prefix.c */
s32 card_devkit_has_directory_name_prefix(s32 count, const u8 *text);

/* card_devkit_poll_first_software_event.c */
s32 card_devkit_poll_first_software_event(void);

/* card_devkit_poll_and_debounce_slot_state.c */
s32 card_devkit_poll_and_debounce_slot_state(void);

/* card_dev_advance_selected_operation.c */
s32 card_dev_advance_selected_operation(void);

/* card_dev_read_save_and_rewrite_header.c */
s32 card_dev_read_save_and_rewrite_header(s32 index, struct CardDevSaveWork *save);

#endif
