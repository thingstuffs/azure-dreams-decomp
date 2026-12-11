#include "common.h"
#include "engine/graphics.h"
#include "shared/runtime_dispatch.h"


/* Uploads the indexed entry's VRAM rows when the entry has work lists and a row list. */
void upload_dispatch_entry_vram_rows(u16 entry_index) {
    DispatchResourceRecord *entry = &dispatch_resource_records[(u16)entry_index & 0xFFFF];
    DispatchEntryHandlers *handlers = entry->handlers;

    if (handlers != 0) {
        DispatchVramRow *rows = handlers->vram_rows;
        if (rows != 0) {
            upload_vram_entry_array(rows);
        }
    }
}
