#include "common.h"
#include "engine/resource.h"

typedef void (*RuntimeFrameCallback)(void);

#include "engine/runtime/runtime_callback_entries.h"

/* Invokes runtime_callback_entries in order until the null terminator. */
void run_frame_callbacks(void) {
    RuntimeFrameCallback *callback_entry = runtime_callback_entries;

    if (*callback_entry != NULL) {
        do {
            (*callback_entry)();
            callback_entry++;
        } while (*callback_entry != NULL);
    }
}
