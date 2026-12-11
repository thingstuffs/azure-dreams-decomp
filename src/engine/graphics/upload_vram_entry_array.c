#include "common.h"
#include "engine/graphics.h"
#include "shared/runtime_dispatch.h"

/* Uploads and caches VRAM strips until an entry with a zero source address is reached. */
void upload_vram_entry_array(DispatchVramRow *entries) {
    while (entries->src_addr) {
        upload_vram_row_and_cache(entries->src_addr, entries->vram_addr, entries->block_count, 0);
        entries++;
    }
}
