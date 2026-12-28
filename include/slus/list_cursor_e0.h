#ifndef SLUS_LIST_CURSOR_E0_H
#define SLUS_LIST_CURSOR_E0_H

#include "common.h"

/* Frame callbacks: run_frame_callbacks calls them in order up to the null entry. */
extern void (*runtime_callback_entries[16])(void);

#endif
