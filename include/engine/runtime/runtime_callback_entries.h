#ifndef ENGINE_RUNTIME_RUNTIME_CALLBACK_ENTRIES_H
#define ENGINE_RUNTIME_RUNTIME_CALLBACK_ENTRIES_H

#include "common.h"

/* Frame callbacks: run_frame_callbacks calls them in order up to the null entry. */
extern void (*runtime_callback_entries[16])(void);

#endif
