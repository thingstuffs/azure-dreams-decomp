#include "common.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "shared/runtime_dispatch.h"


/* Calls file_load_com for each value in the indexed entry's zero-terminated list. */
void load_dispatch_entry_files(u16 entry_index) {
    DispatchResourceRecord *entry;
    DispatchEntryHandlers *record;
    void **callback_args;

    entry = &dispatch_resource_records[entry_index];
    record = entry->handlers;
    if (record == 0) {
        return;
    }
    callback_args = record->files;
    if (callback_args == 0) {
        return;
    }
    if (*callback_args == 0) {
        return;
    }
    do {
        file_load_com(*callback_args);
        callback_args++;
    } while (*callback_args != 0);
}
