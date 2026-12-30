#include "common.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "shared/runtime_dispatch.h"

/* Calls file_load_com for each value in the indexed entry's zero-terminated list. */
void load_dispatch_entry_files(u16 entry_index) {
    DispatchResourceRecord *entry;
    DispatchEntryHandlers *handlers;
    struct CdReadCommand **files;

    entry = &dispatch_resource_records[entry_index];
    handlers = entry->handlers;
    if (handlers == NULL) {
        return;
    }
    files = handlers->files;
    if (files == NULL) {
        return;
    }
    if (*files == NULL) {
        return;
    }
    do {
        file_load_com(*files);
        files++;
    } while (*files != NULL);
}
