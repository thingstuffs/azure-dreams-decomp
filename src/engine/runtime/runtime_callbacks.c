/* Runtime callback-list reset, append and removal using a shared write cursor. */
#include "engine/runtime/runtime_callback_entries.h"
#include "slus.h"

static void (**runtime_callback_write_cursor)(void) = NULL;

/* Resets runtime_callback_write_cursor to the list start and writes the initial null terminator. */
void reset_scene_frame_callback_list(void) {
    runtime_callback_write_cursor = runtime_callback_entries;
    runtime_callback_entries[0] = NULL;
}

/* Append a value to the global word list and restore its zero terminator. */
void append_frame_callback(void (*callback)(void)) {
    *runtime_callback_write_cursor = callback;
    runtime_callback_write_cursor++;
    *runtime_callback_write_cursor = NULL;
}

/* Removes the first matching value from the zero-terminated list and backs up its append cursor. */
void remove_runtime_callback(void (*callback)(void)) {
    void (**entry)(void) = runtime_callback_entries;
    if (*entry != NULL) {
        do {
            if (*entry == callback) {
                runtime_callback_write_cursor--;
                for (;;) {
                    *entry = entry[1];
                    entry++;
                    if (*entry == NULL) {
                        return;
                    }
                }
            }
            entry++;
        } while (*entry != NULL);
    }
}

