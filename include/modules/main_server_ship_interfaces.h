#ifndef MODULES_MAIN_SERVER_SHIP_INTERFACES_H
#define MODULES_MAIN_SERVER_SHIP_INTERFACES_H

#include "common.h"

/* Shared MAIN card-server contracts used by the frontend. */
void card_boot_recheck_selected_channel(void);
void card_boot_init_server(void);
s32 card_boot_format_card_and_wait(s32 card_slot);
s32 card_boot_count_cached_slots(void);
s32 card_boot_erase_slot_file(s32 file_index);
void card_boot_erase_temporary_file(void);

#endif
