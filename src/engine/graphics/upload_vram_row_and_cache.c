#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/data.h"

#include "sdk/libgpu_types.h"
#include "slus.h"

/* Clears all 128 vram_row_upload_cache words from the last entry to the first. */
void clear_vram_row_upload_cache(void) {
    s32 index;

    for (index = 0x7F; index >= 0; index--) {
        vram_row_upload_cache[index] = 0;
    }
}

/* Uploads a palette row of block_count * 16 colors and keeps its source and block count in the cache; flags skip
 * either. */
void upload_vram_row_and_cache(void *colors, s32 clut_id, s32 block_count, s32 skip_flags)
{
    s32 flags = skip_flags;
    s32 slot = (clut_id - 0x7000) >> 6;

    if (!(flags & PALETTES_NOT_SENT)) {
        RECT rect;
        rect.x = ((slot & 0x40) << 1) + ((clut_id & 0x3F) << 4);
        rect.y = (slot & 0x3F) + 0x1C0;
        rect.w = block_count << 4;
        rect.h = 1;
        LoadImage(&rect, colors);
    }
    if (!(flags & PALETTES_NOT_KEPT)) {
        vram_row_upload_cache[slot] = ((u32)colors & 0xFFFFFF) | (block_count << 24);
    }
    if (slot < 0x40 && block_count > 0x10) {
        s32 *cache = vram_row_upload_cache;

        cache[slot + 0x40] = 0;
    }
}
