#ifndef FRONTEND_LIBCARD_SAVE_SLOT_FILES_H
#define FRONTEND_LIBCARD_SAVE_SLOT_FILES_H

#include "common.h"

/* Shared MAIN card-server contracts used by the frontend. */
s32 card_boot_count_cached_slots(void);
s32 card_boot_erase_slot_file(s32 file_index);
void card_boot_erase_temporary_file(void);

#endif
